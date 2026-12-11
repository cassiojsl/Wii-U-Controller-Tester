#include "platform/drc_led.hpp"
#include <nn/acp/client.h>
#include <nn/acp/drcled_cpp.h>

namespace drc_led {
namespace {
bool g_ready = false;  // ACP library started
int g_pattern = -1;    // pattern last sent
}  // namespace

void set(int pattern) {
    if (pattern == g_pattern) return;
    if (!g_ready) {
        ACPInitialize();
        g_ready = true;
    }
    g_pattern = pattern;
    if (pattern < 0) nn::acp::TurnOffDrcLed();
    else nn::acp::TurnOnDrcLed(0, (nn::acp::DrcLedPattern)pattern);
}

void shutdown() {
    if (!g_ready) return;
    nn::acp::TurnOffDrcLed();
    ACPFinalize();
    g_ready = false;
    g_pattern = -1;
}
}  // namespace drc_led
