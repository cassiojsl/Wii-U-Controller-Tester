// The camera library decodes frames into surfaces we hand it, then calls our
// event handler from its own thread. Two surfaces alternate: the handler marks
// one ready, the main loop converts it and hands it back.
#include "platform/camera.hpp"
#include <atomic>
#include <cstdlib>
#include <malloc.h>
#include <camera/camera.h>
#include <coreinit/cache.h>
#include <coreinit/thread.h>
#include <SDL2/SDL.h>
#include "core/camera_image.hpp"

namespace camera {
namespace {
constexpr int kSurfaces = 2;

std::atomic<CAMHandle> g_handle{-1};  // set by the opener thread
void* g_workMem = nullptr;
CAMSurface g_surfaces[kSurfaces];
std::atomic<void*> g_ready{nullptr};   // decoded picture waiting for the main loop
std::atomic<bool> g_detached{false};   // GamePad dropped out
std::atomic<State> g_state{State::Off};
int g_error = 0;
SDL_Thread* g_opener = nullptr;        // opens the camera without stalling the screen

void onEvent(CAMEventData* e) {
    if (e->eventType == CAMERA_DECODE_DONE) {
        g_ready = e->decode.surfaceBuffer;  // a failed decode is resubmitted the same way
    } else if (e->eventType == CAMERA_DRC_DETACH) {
        g_detached = true;
    }
}

void freeAll() {
    for (CAMSurface& s : g_surfaces) {
        free(s.surfaceBuffer);
        s.surfaceBuffer = nullptr;
    }
    free(g_workMem);
    g_workMem = nullptr;
}

void fail(int err) {
    g_error = err;
    g_state = State::Failed;
}

void openNow() {
    g_error = 0;
    g_ready = nullptr;
    g_detached = false;

    CAMSetupInfo setup = {};
    setup.streamInfo.type = CAMERA_STREAM_TYPE_1;
    setup.streamInfo.width = CAMERA_WIDTH;
    setup.streamInfo.height = CAMERA_HEIGHT;
    const int memSize = CAMGetMemReq(&setup.streamInfo);
    if (memSize <= 0) return fail(memSize);
    g_workMem = memalign(0x100, memSize);
    if (!g_workMem) return fail(CAMERA_ERROR_INSUFFICIENT_MEMORY);
    const CAMError segErr = CAMCheckMemSegmentation(g_workMem, memSize);
    if (segErr != CAMERA_ERROR_OK) { freeAll(); return fail(segErr); }
    setup.workMem.size = memSize;
    setup.workMem.pMem = g_workMem;
    setup.eventHandler = onEvent;
    setup.mode.forceDrc = CAMERA_FORCE_DRC_OFF;  // the app keeps drawing the GamePad screen
    setup.mode.fps = CAMERA_FPS_30;
    setup.threadAffinity = OS_THREAD_ATTRIB_AFFINITY_CPU1;

    CAMError err = CAMERA_ERROR_OK;
    const CAMHandle handle = CAMInit(0, &setup, &err);
    if (err != CAMERA_ERROR_OK) { freeAll(); return fail(err); }
    err = CAMOpen(handle);
    if (err != CAMERA_ERROR_OK) { CAMExit(handle); freeAll(); return fail(err); }

    for (CAMSurface& s : g_surfaces) {
        s = {};
        s.surfaceSize = CAMERA_YUV_BUFFER_SIZE;
        s.surfaceBuffer = memalign(CAMERA_YUV_BUFFER_ALIGNMENT, CAMERA_YUV_BUFFER_SIZE);
        s.width = CAMERA_WIDTH;
        s.height = CAMERA_HEIGHT;
        s.pitch = CAMERA_PITCH;
        s.alignment = CAMERA_YUV_BUFFER_ALIGNMENT;
        if (s.surfaceBuffer) CAMSubmitTargetSurface(handle, &s);
    }
    g_handle = handle;  // set last: the main loop starts reading frames from here
}

int openThread(void*) {
    openNow();
    return 0;
}

// Waits for a running open to finish, so close never races it.
void joinOpener() {
    if (!g_opener) return;
    SDL_WaitThread(g_opener, nullptr);
    g_opener = nullptr;
}

void close() {
    joinOpener();
    if (g_handle < 0) return;
    CAMClose(g_handle);
    CAMExit(g_handle);
    freeAll();
    g_handle = -1;
    g_ready = nullptr;
}
}  // namespace

void setActive(bool on) {
    const bool isOn = g_state == State::Starting || g_state == State::Live;
    if (on && g_state == State::Off) {
        g_state = State::Starting;
        g_opener = SDL_CreateThread(openThread, "camera-open", nullptr);
        if (!g_opener) openNow();  // no thread: open here
    }
    else if (!on && isOn) { close(); g_state = State::Off; }
    else if (!on && g_state == State::Failed) { joinOpener(); g_state = State::Off; }  // try again next time the tab opens
}

State state() { return g_state; }
int lastError() { return g_error; }

bool takeFrame(uint8_t* rgba) {
    if (g_state != State::Starting && g_state != State::Live) return false;
    if (g_handle < 0) return false;  // still opening
    if (g_detached) {
        close();
        fail(CAMERA_ERROR_UNINITIALIZED);
        return false;
    }
    void* buf = g_ready.exchange(nullptr);
    if (!buf) return false;
    DCInvalidateRange(buf, CAMERA_YUV_BUFFER_SIZE);  // written by the decoder, not the CPU
    const uint8_t* y = (const uint8_t*)buf;
    nv12ToRgba(y, y + CAMERA_Y_BUFFER_SIZE, CAMERA_WIDTH, CAMERA_HEIGHT, CAMERA_PITCH, 2, rgba);
    for (CAMSurface& s : g_surfaces)
        if (s.surfaceBuffer == buf) CAMSubmitTargetSurface(g_handle, &s);  // reuse it for the next frame
    g_state = State::Live;
    return true;
}
}  // namespace camera
