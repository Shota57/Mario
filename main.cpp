#include "Game.h"

// SDL2 maps main → SDL_main on Windows so that WinMain (in SDL2main.lib)
// can call it correctly.  Do NOT define SDL_MAIN_HANDLED here.
int main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    Game game;
    if (!game.init()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
            "Init failed", SDL_GetError(), nullptr);
        return 1;
    }
    game.run();
    return 0;
}
