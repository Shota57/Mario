#include "HUD.h"
#include "Sprites.h"
#include "Constants.h"

void HUD::update(float dt) {
    if (timeLeft > 0.f) {
        timeLeft -= dt;
        if (timeLeft < 0.f) timeLeft = 0.f;
    }
    timeWarning = (timeLeft < 100.f);
    m_flashTimer += dt;
}

void HUD::draw(SDL_Renderer* r) const {
    // HUD background bar
    SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
    SDL_Rect bar = {0, 0, SCREEN_W, 36};
    SDL_RenderFillRect(r, &bar);

    SDL_Color white = Pal::WHITE;
    SDL_Color gold  = Pal::COIN_YELLOW;
    SDL_Color red   = {255, 80, 80, 255};

    int scale = 2;   // each font pixel = 2 screen pixels
    int top   = 6;

    // MARIO  (left)
    DrawString(r, "MARIO",  8,  top,        scale, white);
    DrawInt   (r, score,    8,  top + 16,   scale, white, 6);

    // x COINS  (center-ish)
    DrawChar  (r, 'x',     220, top,        scale, white);
    DrawInt   (r, coins,   232, top,        scale, white, 2);

    // WORLD
    DrawString(r, "WORLD", 360, top,        scale, white);
    DrawString(r, "1-1",   372, top + 16,   scale, white);

    // TIME  (right)
    SDL_Color timCol = (timeWarning && (int)(m_flashTimer * 4.f) % 2) ? red : white;
    DrawString(r, "TIME",  560, top,        scale, white);
    DrawInt   (r, getTimeInt(), 556, top + 16, scale, timCol, 3);

    // Coin icon (small yellow square)
    SDL_SetRenderDrawColor(r, gold.r, gold.g, gold.b, 255);
    SDL_Rect coinIcon = {206, top + 2, 10, 12};
    SDL_RenderFillRect(r, &coinIcon);

    // Lives indicator  ♥ x N
    DrawString(r, "LIVES", 660, top,     scale, white);
    DrawChar  (r, 'x',     660, top+16,  scale, white);
    DrawInt   (r, lives,   674, top+16,  scale, white, 1);
}
