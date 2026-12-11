#include <atomic>
#include "platform/audio.hpp"
#include <coreinit/cache.h>
#include <malloc.h>
#include <sndcore2/core.h>
#include <sndcore2/device.h>
#include <sndcore2/voice.h>
#include <SDL2/SDL.h>
#include <cstring>
#include <vector>
#include "core/music.hpp"

namespace audio {
namespace {
constexpr int kRate = 48000;

// Music
Playlist* g_music = nullptr;
SDL_AudioDeviceID g_dev = 0;
std::atomic<bool> g_musicOn{false};
bool g_outputOn = false;          // SDL device running (off in the HOME menu)
std::vector<int16_t> g_click;     // navigation blip
std::atomic<size_t> g_clickPos{~size_t(0)};  // next blip sample; past the end = silent

// SDL output: the music (when on) plus the navigation blip on top.
void fillMusic(void*, Uint8* stream, int len) {
    int16_t* out = (int16_t*)stream;
    const int frames = len / 4;
    if (g_musicOn) g_music->render(out, frames);
    else std::memset(stream, 0, len);
    size_t pos = g_clickPos;
    for (int i = 0; i < frames && pos < g_click.size(); ++i, ++pos)
        for (int ch = 0; ch < 2; ++ch) {
            const int v = out[2 * i + ch] + g_click[pos];
            out[2 * i + ch] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    g_clickPos = pos;
}

// Speaker test: one looping mono voice, routed per speaker.
struct ToneBuffer {
    int16_t* data = nullptr;
    uint32_t samples = 0;
};
ToneBuffer g_tones[2];  // Beep, Sweep
AXVoice* g_voice = nullptr;
bool g_weInitAX = false;
bool g_testOn = false;
Tone g_tone = Tone::Beep;
ChannelGains g_gains;

ToneBuffer makeBuffer(Tone tone) {
    std::vector<int16_t> pcm = makeTone(tone, kRate);
    ToneBuffer b;
    b.samples = (uint32_t)pcm.size();
    b.data = (int16_t*)memalign(64, pcm.size() * 2);  // the sound DSP reads it straight from memory
    if (!b.data) return ToneBuffer();
    std::memcpy(b.data, pcm.data(), pcm.size() * 2);
    DCFlushRange(b.data, pcm.size() * 2);
    return b;
}

uint16_t vol(float gain) { return (uint16_t)(gain * 0x8000); }  // 0x8000 = full volume

void startVoice() {
    const ToneBuffer& b = g_tones[(int)g_tone];
    if (!g_voice || !b.data) return;

    AXVoiceDeviceMixData tv[6], drc[4];
    std::memset(tv, 0, sizeof(tv));  // the TV stays silent: only the GamePad is tested
    std::memset(drc, 0, sizeof(drc));
    drc[0].bus[0].volume = vol(g_gains.drcL);
    drc[1].bus[0].volume = vol(g_gains.drcR);

    AXVoiceOffsets offs{};
    offs.dataType = AX_VOICE_FORMAT_LPCM16;
    offs.loopingEnabled = AX_VOICE_LOOP_ENABLED;
    offs.loopOffset = 0;
    offs.endOffset = b.samples - 1;
    offs.currentOffset = 0;
    offs.data = b.data;

    AXVoiceVeData ve{0x8000, 0};
    AXVoiceBegin(g_voice);
    AXSetVoiceState(g_voice, AX_VOICE_STATE_STOPPED);
    AXSetVoiceType(g_voice, 0);
    AXSetVoiceVe(g_voice, &ve);
    AXSetVoiceDeviceMix(g_voice, AX_DEVICE_TYPE_TV, 0, tv);
    AXSetVoiceDeviceMix(g_voice, AX_DEVICE_TYPE_DRC, 0, drc);
    AXSetVoiceSrcType(g_voice, AX_VOICE_SRC_TYPE_LINEAR);
    AXSetVoiceSrcRatio(g_voice, (float)kRate / AXGetInputSamplesPerSec());
    AXSetVoiceOffsets(g_voice, &offs);
    AXSetVoiceState(g_voice, AX_VOICE_STATE_PLAYING);
    AXVoiceEnd(g_voice);
}

void stopVoice() {
    if (!g_voice) return;
    AXVoiceBegin(g_voice);
    AXSetVoiceState(g_voice, AX_VOICE_STATE_STOPPED);
    AXVoiceEnd(g_voice);
}

bool sameGains(const ChannelGains& a, const ChannelGains& b) {
    return a.drcL == b.drcL && a.drcR == b.drcR;
}
}  // namespace

bool init() {
    // Music through SDL (it plays on both the TV and the GamePad).
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
        g_music = new Playlist(playlistSongs(), kRate);
        g_music->setVolume(kMusicVolume);
        g_click = makeClick(kRate);
        SDL_AudioSpec want{};
        want.freq = kRate;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 1024;
        want.callback = fillMusic;
        g_dev = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);  // SDL converts if needed
    }

    // Speaker test voice. SDL normally has the sound system running already.
    if (!AXIsInit()) {
        AXInit();
        g_weInitAX = true;
    }
    g_tones[0] = makeBuffer(Tone::Beep);
    g_tones[1] = makeBuffer(Tone::Sweep);
    g_voice = AXAcquireVoice(31, nullptr, nullptr);
    return g_dev != 0 || g_voice != nullptr;
}

void setMusic(bool play) { g_musicOn = play; }

void setOutput(bool on) {
    if (!g_dev || on == g_outputOn) return;
    g_outputOn = on;
    SDL_PauseAudioDevice(g_dev, on ? 0 : 1);
}

void click() {
    if (g_outputOn) g_clickPos = 0;  // the callback plays it from the start
}

void setTest(bool playing, Tone tone, ChannelGains gains) {
    if (playing == g_testOn && (!playing || (tone == g_tone && sameGains(gains, g_gains)))) return;
    g_testOn = playing;
    g_tone = tone;
    g_gains = gains;
    if (playing) startVoice();
    else stopVoice();
}

void silence() {
    setMusic(false);
    setOutput(false);
    setTest(false, g_tone, g_gains);
}

void shutdown() {
    silence();
    if (g_voice) { AXFreeVoice(g_voice); g_voice = nullptr; }
    if (g_dev) { SDL_CloseAudioDevice(g_dev); g_dev = 0; }
    delete g_music;
    g_music = nullptr;
    for (ToneBuffer& b : g_tones) { free(b.data); b = ToneBuffer(); }
    if (g_weInitAX) { AXQuit(); g_weInitAX = false; }
}
}  // namespace audio
