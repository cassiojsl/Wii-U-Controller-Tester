#include "platform/mic.hpp"
#include <coreinit/cache.h>
#include <malloc.h>
#include <mic/mic.h>

namespace mic {
namespace {
constexpr int kSamples = 0x2800;  // the smallest ring buffer the library accepts

MICWorkMemory g_work;
int16_t* g_buf = nullptr;
MICHandle g_handle = -1;
bool g_open = false;
bool g_failed = false;  // don't retry every frame if the mic can't be opened
MicLevel g_last;

bool open() {
    g_buf = (int16_t*)memalign(0x40, kSamples * sizeof(int16_t));
    if (!g_buf) return false;
    g_work.sampleMaxCount = kSamples;
    g_work.sampleBuffer = g_buf;
    MICError err = MIC_ERROR_OK;
    g_handle = MICInit(MIC_INSTANCE_0, 0, &g_work, &err);
    if (err == MIC_ERROR_OK && MICOpen(g_handle) == MIC_ERROR_OK) return true;
    if (err == MIC_ERROR_OK) MICUninit(g_handle);
    free(g_buf);
    g_buf = nullptr;
    return false;
}

void close() {
    MICClose(g_handle);
    MICUninit(g_handle);
    free(g_buf);
    g_buf = nullptr;
    g_last = MicLevel();
}
}  // namespace

void setActive(bool on) {
    if (on == g_open) return;
    if (on) {
        if (g_failed) return;
        g_open = open();
        g_failed = !g_open;
    } else {
        close();
        g_open = false;
        g_failed = false;  // try again next time the test opens
    }
}

bool read(MicLevel& out) {
    if (!g_open) return false;
    MICStatus st;
    if (MICGetStatus(g_handle, &st) != MIC_ERROR_OK) return false;
    if (st.availableData > 0) {
        DCInvalidateRange(g_buf, kSamples * sizeof(int16_t));  // filled by hardware, not the CPU
        g_last = micLevel(g_buf, kSamples, st.bufferPos, st.availableData);
        MICSetDataConsumed(g_handle, st.availableData);
    }
    out = g_last;
    return true;
}

void shutdown() { setActive(false); }
}  // namespace mic
