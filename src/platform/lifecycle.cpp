#include "platform/lifecycle.hpp"
#include <SDL2/SDL.h>
#include <coreinit/systeminfo.h>
#include <sysapp/launch.h>

namespace {
bool g_inited = false;
bool g_quit = false;
void (*g_onBackground)() = nullptr;
bool g_foreground = true;
bool g_leaving = false;

// Runs inside the event pump, before the system takes the screen.
int watch(void*, SDL_Event* e) {
    if (e->type == SDL_APP_WILLENTERBACKGROUND) {
        g_foreground = false;
        if (g_onBackground) g_onBackground();
    }
    if (e->type == SDL_APP_WILLENTERFOREGROUND || e->type == SDL_APP_DIDENTERFOREGROUND) g_foreground = true;
    return 0;
}
}

namespace lifecycle {
bool init() {
    if (g_inited) return true;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    g_inited = true;
    g_quit = false;
    SDL_AddEventWatch(watch, nullptr);
    return true;
}

bool running() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) g_quit = true;
    }
    return !g_quit;
}

void setHomeMenu(bool on) {
    static int last = -1;
    if (last == (int)on) return;
    last = on;
    OSEnableHomeButtonMenu(on ? TRUE : FALSE);
}

void exitToMenu() {
    if (g_leaving) return;
    g_leaving = true;
    SYSLaunchMenu();  // ProcUI then asks the app to quit and SDL sends SDL_QUIT
}

void onBackground(void (*fn)()) { g_onBackground = fn; }

bool foreground() { return g_foreground; }

void shutdown() {
    if (!g_inited) return;
    g_inited = false;
    SDL_DelEventWatch(watch, nullptr);
    SDL_Quit();
}
}  // namespace lifecycle
