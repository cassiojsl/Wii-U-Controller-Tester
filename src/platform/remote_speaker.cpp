// The Wii Remote speaker takes 4-bit ADPCM at 3000 Hz, 40 samples (20 bytes) per packet.
// A small thread encodes the beep and sends one packet about every 13 ms.
#include "platform/remote_speaker.hpp"
#include <SDL2/SDL.h>
#include <atomic>
#include <vector>
#include <padscore/wpad.h>
#include "core/sound_test.hpp"

namespace remote_speaker {
namespace {
constexpr int kRate = 3000;
constexpr int kPacketSamples = 40;

std::atomic<int> g_chan{-1};        // channel that should beep
std::atomic<bool> g_ready{false};   // speaker switched on and playing
std::atomic<bool> g_quit{false};
SDL_Thread* g_thread = nullptr;
std::vector<int16_t> g_tone;

void onPlay(WPADChan, WPADError err) { g_ready = err == WPAD_ERROR_NONE; }
void onOn(WPADChan chan, WPADError err) {
    if (err == WPAD_ERROR_NONE) WPADControlSpeaker(chan, WPAD_SPEAKER_CMD_PLAY, onPlay);
}

int streamLoop(void*) {
    WENCParams enc = {};
    bool fresh = true;
    size_t pos = 0;
    const double period = (double)kPacketSamples / kRate;  // seconds per packet
    double next = SDL_GetTicks() / 1000.0;
    while (!g_quit) {
        const int chan = g_chan;
        if (!g_ready || chan < 0) {
            fresh = true;
            SDL_Delay(5);
            next = SDL_GetTicks() / 1000.0;
            continue;
        }
        if (WPADCanSendStreamData((WPADChan)chan)) {
            int16_t samples[kPacketSamples];
            for (int16_t& s : samples) {
                s = g_tone[pos];
                pos = (pos + 1) % g_tone.size();
            }
            uint8_t packet[kPacketSamples / 2];
            WENCGetEncodeData(&enc, fresh ? WENC_MODE_RESET : WENC_MODE_CONTINUE, samples, kPacketSamples, packet);
            fresh = false;
            WPADSendStreamData((WPADChan)chan, packet, sizeof(packet));
        }
        next += period;
        const double wait = next - SDL_GetTicks() / 1000.0;
        if (wait > 0) SDL_Delay((Uint32)(wait * 1000));
        else next = SDL_GetTicks() / 1000.0;  // fell behind: don't burst to catch up
    }
    return 0;
}
}  // namespace

void init() {
    g_tone = makeTone(Tone::Beep, kRate);
    g_quit = false;
    g_thread = SDL_CreateThread(streamLoop, "remote_speaker", nullptr);
}

void play(int chan) {
    const int old = g_chan;
    if (chan == old) return;
    g_ready = false;
    if (old >= 0) WPADControlSpeaker((WPADChan)old, WPAD_SPEAKER_CMD_OFF, nullptr);
    g_chan = chan;
    if (chan >= 0) WPADControlSpeaker((WPADChan)chan, WPAD_SPEAKER_CMD_ON, onOn);
}

void shutdown() {
    play(-1);
    g_quit = true;
    if (g_thread) SDL_WaitThread(g_thread, nullptr);
    g_thread = nullptr;
}
}  // namespace remote_speaker
