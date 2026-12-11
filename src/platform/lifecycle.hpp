#pragma once
// Application lifecycle. On Wii U the SDL video driver owns ProcUI
// (foreground/background/exit); SDL_QUIT is delivered when the system asks us to leave.
// The system HOME menu can be turned off so HOME can be tested like any button.
namespace lifecycle {
bool init();      // SDL_Init(video). false on failure.
void setHomeMenu(bool on);  // turns the system HOME menu on or off
bool running();   // pumps events; false once HOME/exit was requested.
void onBackground(void (*fn)());  // called right away when the app loses the screen (HOME menu)
bool foreground();                // false while the HOME menu (or another app) has the screen
void exitToMenu();  // go back to the Wii U Menu; running() turns false once the system lets go
void shutdown();  // idempotent; SDL_Quit (-> ProcUIShutdown).
}
