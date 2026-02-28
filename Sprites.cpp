#include "Sprites.h"
#include "Constants.h"
#include <cmath>
#include <cstring>
#include <cstdio>

// ── SDL helper macros ─────────────────────────────────────────────────────────
static void setColor(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}
static void fillRect(SDL_Renderer* r, int x, int y, int w, int h) {
    SDL_Rect rect = {x, y, w, h};
    SDL_RenderFillRect(r, &rect);
}
static void fr(SDL_Renderer* r, SDL_Color c, int x, int y, int w, int h) {
    setColor(r, c);
    fillRect(r, x, y, w, h);
}

// ── Bitmap font (5×7 per glyph, 2-bit row bitmask) ───────────────────────────
// Each glyph: 7 rows of 5 bits (MSB = left pixel)
static uint8_t FONT[128][7] = {};
static const bool FONT_INIT = []() {
    auto s = [](int i, uint8_t a, uint8_t b, uint8_t c, uint8_t d,
                         uint8_t e, uint8_t f, uint8_t g) {
        FONT[i][0]=a; FONT[i][1]=b; FONT[i][2]=c; FONT[i][3]=d;
        FONT[i][4]=e; FONT[i][5]=f; FONT[i][6]=g;
    };
    // digits
    s(0x30, 0x0E,0x11,0x13,0x15,0x19,0x11,0x0E);
    s(0x31, 0x04,0x0C,0x04,0x04,0x04,0x04,0x0E);
    s(0x32, 0x0E,0x11,0x01,0x06,0x08,0x10,0x1F);
    s(0x33, 0x0E,0x11,0x01,0x06,0x01,0x11,0x0E);
    s(0x34, 0x02,0x06,0x0A,0x12,0x1F,0x02,0x02);
    s(0x35, 0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E);
    s(0x36, 0x0E,0x10,0x10,0x1E,0x11,0x11,0x0E);
    s(0x37, 0x1F,0x01,0x02,0x04,0x08,0x08,0x08);
    s(0x38, 0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E);
    s(0x39, 0x0E,0x11,0x11,0x0F,0x01,0x11,0x0E);
    // uppercase letters
    s(0x41, 0x0E,0x11,0x11,0x1F,0x11,0x11,0x11); // A
    s(0x42, 0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E); // B
    s(0x43, 0x0E,0x11,0x10,0x10,0x10,0x11,0x0E); // C
    s(0x44, 0x1C,0x12,0x11,0x11,0x11,0x12,0x1C); // D
    s(0x45, 0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F); // E
    s(0x46, 0x1F,0x10,0x10,0x1E,0x10,0x10,0x10); // F
    s(0x47, 0x0E,0x11,0x10,0x17,0x11,0x11,0x0E); // G
    s(0x48, 0x11,0x11,0x11,0x1F,0x11,0x11,0x11); // H
    s(0x49, 0x0E,0x04,0x04,0x04,0x04,0x04,0x0E); // I
    s(0x4A, 0x07,0x02,0x02,0x02,0x12,0x12,0x0C); // J
    s(0x4B, 0x11,0x12,0x14,0x18,0x14,0x12,0x11); // K
    s(0x4C, 0x10,0x10,0x10,0x10,0x10,0x10,0x1F); // L
    s(0x4D, 0x11,0x1B,0x15,0x11,0x11,0x11,0x11); // M
    s(0x4E, 0x11,0x19,0x15,0x13,0x11,0x11,0x11); // N
    s(0x4F, 0x0E,0x11,0x11,0x11,0x11,0x11,0x0E); // O
    s(0x50, 0x1E,0x11,0x11,0x1E,0x10,0x10,0x10); // P
    s(0x51, 0x0E,0x11,0x11,0x11,0x15,0x12,0x0D); // Q
    s(0x52, 0x1E,0x11,0x11,0x1E,0x14,0x12,0x11); // R
    s(0x53, 0x0E,0x11,0x10,0x0E,0x01,0x11,0x0E); // S
    s(0x54, 0x1F,0x04,0x04,0x04,0x04,0x04,0x04); // T
    s(0x55, 0x11,0x11,0x11,0x11,0x11,0x11,0x0E); // U
    s(0x56, 0x11,0x11,0x11,0x11,0x0A,0x0A,0x04); // V
    s(0x57, 0x11,0x11,0x15,0x15,0x1B,0x1B,0x11); // W
    s(0x58, 0x11,0x11,0x0A,0x04,0x0A,0x11,0x11); // X
    s(0x59, 0x11,0x11,0x0A,0x04,0x04,0x04,0x04); // Y
    s(0x5A, 0x1F,0x01,0x02,0x04,0x08,0x10,0x1F); // Z
    // misc
    s(0x20, 0x00,0x00,0x00,0x00,0x00,0x00,0x00); // space
    s(0x2D, 0x00,0x00,0x00,0x1F,0x00,0x00,0x00); // -
    s(0x2E, 0x00,0x00,0x00,0x00,0x00,0x00,0x04); // .
    s(0x78, 0x11,0x11,0x0A,0x04,0x0A,0x11,0x11); // x
    return true;
}();

void DrawChar(SDL_Renderer* r, char c, int x, int y, int scale, SDL_Color col) {
    unsigned char uc = (unsigned char)c;
    if (uc >= 128) return;
    const uint8_t* glyph = FONT[uc];
    setColor(r, col);
    for (int row = 0; row < 7; row++) {
        for (int bit = 0; bit < 5; bit++) {
            if (glyph[row] & (0x10 >> bit)) {
                fillRect(r, x + bit * scale, y + row * scale, scale, scale);
            }
        }
    }
}

void DrawString(SDL_Renderer* r, const char* s, int x, int y, int scale, SDL_Color col) {
    int cx = x;
    while (*s) {
        DrawChar(r, *s++, cx, y, scale, col);
        cx += 6 * scale;
    }
}

void DrawInt(SDL_Renderer* r, int n, int x, int y, int scale, SDL_Color col, int minDigits) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", n);
    int len = (int)strlen(buf);
    // Pad with leading zeros
    int pad = minDigits - len;
    int cx = x;
    for (int i = 0; i < pad; i++) { DrawChar(r, '0', cx, y, scale, col); cx += 6 * scale; }
    DrawString(r, buf, cx, y, scale, col);
}

// ── Background ────────────────────────────────────────────────────────────────
void DrawBackground(SDL_Renderer* r, float cameraX) {
    // Sky
    fr(r, Pal::SKY, 0, 0, SCREEN_W, SCREEN_H);

    // Back hills (light green)
    SDL_Color hillCol  = {80,  148, 84,  255};
    SDL_Color hillHigh = {128, 196, 128, 255};
    float hx = 0.f;
    for (int i = 0; i < 6; i++) {
        int sx = (int)(hx - cameraX * 0.3f);
        sx = ((sx % (SCREEN_W + 120)) + (SCREEN_W + 120)) % (SCREEN_W + 120) - 60;
        int sy = SCREEN_H - 8 * TILE_SIZE;
        fr(r, hillCol, sx, sy + 24, 80, 40);
        fr(r, hillCol, sx + 8, sy, 64, 48);
        fr(r, hillHigh, sx + 20, sy - 4, 40, 12);
        hx += 180.f;
    }

    // Clouds (white + light blue)
    SDL_Color cloudMain = {252, 252, 252, 255};
    SDL_Color cloudSha  = {188, 220, 252, 255};
    float cx0 = 0.f;
    for (int i = 0; i < 5; i++) {
        int sx = (int)(cx0 - cameraX * 0.2f);
        sx = ((sx % (SCREEN_W + 160)) + (SCREEN_W + 160)) % (SCREEN_W + 160) - 80;
        int sy = 2 * TILE_SIZE + (i % 2) * TILE_SIZE;
        // Simple cloud: 3 circles represented as rects
        fr(r, cloudSha,  sx,      sy + 10, 64, 20);
        fr(r, cloudMain, sx + 8,  sy + 4,  48, 24);
        fr(r, cloudMain, sx + 16, sy,      32, 28);
        fr(r, cloudMain, sx + 4,  sy + 12, 56, 16);
        cx0 += 220.f;
    }

    // Distant bushes
    SDL_Color bushCol = {56, 136, 56, 255};
    float bx = 30.f;
    for (int i = 0; i < 7; i++) {
        int sx = (int)(bx - cameraX * 0.6f);
        sx = ((sx % (SCREEN_W + 100)) + (SCREEN_W + 100)) % (SCREEN_W + 100) - 50;
        int sy = SCREEN_H - 3 * TILE_SIZE;
        fr(r, bushCol, sx,      sy + 8, 40, 16);
        fr(r, bushCol, sx + 6,  sy,     28, 22);
        fr(r, bushCol, sx + 14, sy - 6, 12, 28);
        bx += 160.f;
    }
}

// ── Tile drawing ──────────────────────────────────────────────────────────────
void DrawTile(SDL_Renderer* r, TileType t, int sx, int sy, int sz, float bumpOffsetY) {
    int y = sy + (int)bumpOffsetY;
    switch (t) {
    case TileType::GROUND:
        fr(r, Pal::GROUND,     sx,      y + 4,      sz,      sz - 4);
        fr(r, Pal::GROUND_TOP, sx,      y,           sz,      6);
        // Grid lines
        fr(r, Pal::BRICK_LINE, sx,      y + 6,       sz,      2);
        for (int i = 1; i < sz / 8; i++)
            fr(r, Pal::BRICK_LINE, sx + i * 8, y + 4, 2, sz - 4);
        break;

    case TileType::BRICK:
        fr(r, Pal::BRICK,      sx,      y,           sz,      sz);
        fr(r, Pal::BRICK_LINE, sx,      y,           sz,      2);
        fr(r, Pal::BRICK_LINE, sx,      y + sz/2,    sz,      2);
        for (int i = 1; i < sz / 8; i++) {
            fr(r, Pal::BRICK_LINE, sx + i * 8,      y + 2,      2, sz/2 - 2);
            fr(r, Pal::BRICK_LINE, sx + i * 8 + 4,  y + sz/2 + 2, 2, sz/2 - 4);
        }
        fr(r, Pal::BRICK_LINE, sx,      y,           2,       sz);
        fr(r, Pal::BRICK_LINE, sx+sz-2, y,           2,       sz);
        break;

    case TileType::QUESTION_COIN:
    case TileType::QUESTION_MUSHROOM:
    case TileType::QUESTION_STAR: {
        fr(r, Pal::QUESTION,     sx,      y,           sz,      sz);
        fr(r, Pal::QUESTION_SYM, sx,      y,           sz,      2);
        fr(r, Pal::QUESTION_SYM, sx,      y + sz - 2,  sz,      2);
        fr(r, Pal::QUESTION_SYM, sx,      y,           2,       sz);
        fr(r, Pal::QUESTION_SYM, sx+sz-2, y,           2,       sz);
        // '?' symbol
        int px = sx + sz/2 - 4, py = y + 4;
        fr(r, Pal::QUESTION_SYM, px-2, py,     10, 2);
        fr(r, Pal::QUESTION_SYM, px+6, py+2,   2,  6);
        fr(r, Pal::QUESTION_SYM, px,   py+6,   8,  2);
        fr(r, Pal::QUESTION_SYM, px+2, py+8,   4,  2);
        fr(r, Pal::QUESTION_SYM, px+2, py+12,  4,  2);
        break;
    }

    case TileType::QUESTION_USED:
        fr(r, Pal::USED_BLOCK,   sx,      y,           sz,      sz);
        fr(r, Pal::BRICK_LINE,   sx,      y,           sz,      2);
        fr(r, Pal::BRICK_LINE,   sx,      y + sz - 2,  sz,      2);
        fr(r, Pal::BRICK_LINE,   sx,      y,           2,       sz);
        fr(r, Pal::BRICK_LINE,   sx+sz-2, y,           2,       sz);
        break;

    case TileType::PIPE_TOP_L:
        fr(r, Pal::PIPE_DARK,  sx,      y,           sz,      sz);
        fr(r, Pal::PIPE_GREEN, sx + 2,  y + 2,       sz - 4,  sz - 2);
        fr(r, Pal::PIPE_LIGHT, sx + 4,  y + 4,       8,       sz - 6);
        break;

    case TileType::PIPE_TOP_R:
        fr(r, Pal::PIPE_DARK,  sx,      y,           sz,      sz);
        fr(r, Pal::PIPE_GREEN, sx,      y + 2,       sz - 2,  sz - 2);
        fr(r, Pal::PIPE_DARK,  sx + sz - 4, y + 2,   4,       sz - 2);
        break;

    case TileType::PIPE_BODY_L:
        fr(r, Pal::PIPE_GREEN, sx + 2,  y,           sz - 2,  sz);
        fr(r, Pal::PIPE_LIGHT, sx + 4,  y,           8,       sz);
        fr(r, Pal::PIPE_DARK,  sx,      y,           2,       sz);
        break;

    case TileType::PIPE_BODY_R:
        fr(r, Pal::PIPE_GREEN, sx,      y,           sz - 2,  sz);
        fr(r, Pal::PIPE_DARK,  sx+sz-2, y,           2,       sz);
        break;

    case TileType::STEP:
        fr(r, Pal::GROUND,     sx,      y,           sz,      sz);
        fr(r, Pal::GROUND_TOP, sx,      y,           sz,      4);
        fr(r, Pal::BRICK_LINE, sx,      y,           sz,      2);
        fr(r, Pal::BRICK_LINE, sx,      y,           2,       sz);
        break;

    case TileType::CASTLE_BLOCK:
        fr(r, Pal::CASTLE_WALL, sx,     y,           sz,      sz);
        fr(r, Pal::CASTLE_DARK, sx,     y,           2,       sz);
        fr(r, Pal::CASTLE_DARK, sx,     y,           sz,      2);
        fr(r, Pal::CASTLE_DARK, sx+sz-2,y,           2,       sz);
        fr(r, Pal::CASTLE_DARK, sx,     y+sz-2,      sz,      2);
        break;

    case TileType::FLAG_POLE:
        fr(r, Pal::FLAG_GRAY, sx + sz/2 - 2, y, 4, sz);
        break;

    case TileType::COIN: {
        int cx = sx + sz/2 - 5, cy = y + sz/2 - 8;
        fr(r, Pal::COIN_YELLOW, cx,     cy,    10, 16);
        fr(r, Pal::COIN_YELLOW, cx - 2, cy + 4, 14, 8);
        fr(r, {200,160,0,255},  cx + 2, cy + 2, 6,  12);
        break;
    }

    default: break;
    }
}

// ── Flagpole + flag ────────────────────────────────────────────────────────────
void DrawFlagPole(SDL_Renderer* r, int sx, int topSY, int botSY) {
    fr(r, Pal::FLAG_GRAY, sx + TILE_SIZE/2 - 2, topSY, 4, botSY - topSY);
    // Ball on top
    fr(r, Pal::COIN_YELLOW, sx + TILE_SIZE/2 - 6, topSY - 8, 12, 12);
}

void DrawFlag(SDL_Renderer* r, int sx, int sy) {
    fr(r, Pal::FLAG_GREEN, sx,      sy,      24, 16);
    fr(r, Pal::WHITE,      sx + 4,  sy + 4,  8,  4);
}

void DrawCastle(SDL_Renderer* r, int sx, int sy) {
    // Drawn via tiles; this function draws extra window/door detail if needed
    (void)r; (void)sx; (void)sy;
}

// ── Mario drawing ─────────────────────────────────────────────────────────────
// Each sub-sprite is described in a local coordinate system; origin = top-left of bounding rect
// Scale unit: 2 px (each NES pixel = 2 screen pixels)
void DrawMario(SDL_Renderer* r, int sx, int sy,
               bool facingRight, PlayerState pstate, MarioSize msize,
               float animTimer, bool starPower) {
    // Star power rainbow flash
    SDL_Color hatColor = Pal::MARIO_RED;
    if (starPower) {
        int t = (int)(animTimer * 15.f) % 6;
        static const SDL_Color rainbow[6] = {
            {255,0,0,255},{255,128,0,255},{255,255,0,255},
            {0,200,0,255},{0,100,255,255},{180,0,255,255}
        };
        hatColor = rainbow[t];
    }

    bool small = (msize == MarioSize::SMALL);
    int  W = 32;
    int  frame = (int)(animTimer * 10.f) % 3;

    // Mirror horizontally if facing left
    auto rect = [&](int lx, int ly, int lw, int lh) {
        int rx = facingRight ? sx + lx : sx + W - lx - lw;
        fillRect(r, rx, sy + ly, lw, lh);
    };

    if (small) {
        // ── Small Mario (32×32) ───────────────────────────────────────────────
        // Hat
        setColor(r, hatColor);
        rect(10, 0, 14, 6);
        rect(6,  4, 20, 6);
        // Face
        setColor(r, Pal::MARIO_SKIN);
        rect(8,  8, 18, 10);
        // Eye
        setColor(r, Pal::MARIO_BROWN);
        rect(14, 10, 4, 4);
        // Nose
        setColor(r, Pal::MARIO_SKIN);
        rect(20, 12, 6, 4);
        // Mustache
        setColor(r, Pal::MARIO_BROWN);
        rect(8, 14, 10, 2);
        rect(18,14, 8,  2);
        // Body/overalls
        setColor(r, Pal::MARIO_RED);
        rect(8, 18, 16, 6);
        setColor(r, Pal::MARIO_BLUE);
        rect(4, 18, 4, 6);
        rect(24,18, 4, 6);
        rect(6, 24, 20, 4);
        // Legs/feet – animate when walking
        setColor(r, Pal::MARIO_BLUE);
        if (pstate == PlayerState::IDLE || pstate == PlayerState::JUMPING) {
            rect(6,  28, 8, 4);
            rect(18, 28, 8, 4);
        } else {
            if (frame == 0)      { rect(6, 28, 8, 4); rect(18, 28, 8, 4); }
            else if (frame == 1) { rect(4, 26, 8, 6); rect(20, 28, 8, 4); }
            else                 { rect(6, 28, 8, 4); rect(20, 26, 8, 6); }
        }
        // Shoes
        setColor(r, Pal::MARIO_BROWN);
        rect(4, 28, 10, 4);
        rect(18,28, 10, 4);
        // Arm/hand
        setColor(r, Pal::MARIO_SKIN);
        rect(2,  18, 6,  6);
        rect(24, 18, 6,  6);
    } else {
        // ── Super Mario (32×64) ───────────────────────────────────────────────
        // Hat
        setColor(r, hatColor);
        rect(10, 0, 14, 6);
        rect(6,  4, 20, 6);
        // Face
        setColor(r, Pal::MARIO_SKIN);
        rect(8,  8, 18, 12);
        // Eye
        setColor(r, Pal::MARIO_BROWN);
        rect(14, 10, 4, 4);
        // Nose + mustache
        setColor(r, Pal::MARIO_SKIN);
        rect(20, 12, 6, 4);
        setColor(r, Pal::MARIO_BROWN);
        rect(8, 16, 10, 2);
        rect(18,16, 8,  2);
        // Shirt
        setColor(r, Pal::MARIO_RED);
        rect(6, 20, 20, 12);
        // Overalls
        setColor(r, Pal::MARIO_BLUE);
        rect(4, 22, 4, 8);
        rect(24,22, 4, 8);
        rect(4, 32, 24, 8);
        // Belt
        setColor(r, Pal::MARIO_BROWN);
        rect(4, 30, 24, 4);
        // Legs
        setColor(r, Pal::MARIO_BLUE);
        int lframe = (int)(animTimer * 8.f) % 3;
        if (pstate == PlayerState::IDLE || pstate == PlayerState::JUMPING) {
            rect(6,  40, 10, 16);
            rect(18, 40, 10, 16);
        } else if (lframe == 0) {
            rect(6,  40, 10, 14); rect(18, 40, 10, 16);
        } else if (lframe == 1) {
            rect(4,  38, 10, 18); rect(20, 40, 10, 16);
        } else {
            rect(6,  40, 10, 16); rect(20, 38, 10, 18);
        }
        // Shoes
        setColor(r, Pal::MARIO_BROWN);
        rect(4,  54, 12, 6);
        rect(18, 54, 12, 6);
        // Arms
        setColor(r, Pal::MARIO_RED);
        rect(0,  20, 6, 12);
        rect(26, 20, 6, 12);
        setColor(r, Pal::MARIO_SKIN);
        rect(0,  30, 6, 6);
        rect(26, 30, 6, 6);
    }
}

// ── Goomba drawing ────────────────────────────────────────────────────────────
void DrawGoomba(SDL_Renderer* r, int sx, int sy,
                bool facingRight, EnemyState state, float animTimer) {
    int W = 28, H = 28;
    int frame = (int)(animTimer * 8.f) % 2;

    if (state == EnemyState::STOMPED) {
        // Squished flat
        fr(r, Pal::GOOMBA_BODY, sx,      sy + H - 10, W, 10);
        fr(r, Pal::GOOMBA_FEET, sx,      sy + H - 4,  W,  4);
        fr(r, Pal::GOOMBA_EYES, sx + 4,  sy + H - 10, 6,  4);
        fr(r, Pal::GOOMBA_EYES, sx + 18, sy + H - 10, 6,  4);
        return;
    }

    // Body (mushroom-cap shape)
    fr(r, Pal::GOOMBA_BODY, sx + 2,  sy,     W - 4, H / 2);
    fr(r, Pal::GOOMBA_BODY, sx,      sy + H/2, W,   H/2);

    // Cap shading
    fr(r, {140,88,20,255}, sx + 4, sy + 2, W - 8, 4);

    // Eyes
    fr(r, Pal::WHITE,       sx + 4,  sy + 8, 6, 6);
    fr(r, Pal::WHITE,       sx + 18, sy + 8, 6, 6);
    fr(r, Pal::GOOMBA_EYES, sx + 4,  sy + 10, 4, 4);
    fr(r, Pal::GOOMBA_EYES, sx + 20, sy + 10, 4, 4);
    // Angry eyebrows
    if (facingRight) {
        fr(r, Pal::GOOMBA_EYES, sx + 3, sy + 7, 8, 2);
        fr(r, Pal::GOOMBA_EYES, sx + 17,sy + 8, 8, 2);
    } else {
        fr(r, Pal::GOOMBA_EYES, sx + 17,sy + 7, 8, 2);
        fr(r, Pal::GOOMBA_EYES, sx + 3, sy + 8, 8, 2);
    }

    // Feet (alternating with walk animation)
    fr(r, Pal::GOOMBA_FEET, sx,       sy + 22, 12, 6);
    fr(r, Pal::GOOMBA_FEET, sx + W-12,sy + 22, 12, 6);
    if (frame == 1) {
        // Shift feet slightly
        fr(r, Pal::GOOMBA_BODY, sx,       sy + 22, 12, 6);
        fr(r, Pal::GOOMBA_FEET, sx - 2,   sy + 20, 12, 8);
        fr(r, Pal::GOOMBA_FEET, sx + W-10,sy + 22, 12, 6);
    }
}

// ── Koopa drawing ─────────────────────────────────────────────────────────────
void DrawKoopa(SDL_Renderer* r, int sx, int sy,
               bool facingRight, EnemyState state, float animTimer) {
    int frame = (int)(animTimer * 8.f) % 2;

    if (state == EnemyState::SHELL_IDLE || state == EnemyState::SHELL_MOVING) {
        // Shell
        fr(r, Pal::KOOPA_SHELL, sx + 2,  sy,      22, 26);
        fr(r, Pal::PIPE_DARK,   sx + 4,  sy + 2,  18, 22);
        fr(r, Pal::KOOPA_SHELL, sx + 6,  sy + 4,  14, 18);
        // Cross pattern
        fr(r, Pal::PIPE_DARK,   sx + 12, sy,       2, 26);
        fr(r, Pal::PIPE_DARK,   sx + 2,  sy + 12, 22,  2);
        return;
    }

    // Shell body
    fr(r, Pal::KOOPA_SHELL, sx + 2,  sy + 12, 22, 20);
    fr(r, Pal::PIPE_DARK,   sx + 4,  sy + 14, 18, 16);
    fr(r, Pal::KOOPA_SHELL, sx + 6,  sy + 16, 14, 12);

    // Head + neck
    fr(r, Pal::KOOPA_SKIN, sx + 6,  sy,      16, 14);
    // Eye
    fr(r, Pal::WHITE,      sx + (facingRight ? 14 : 4), sy + 4, 6, 6);
    fr(r, {0,0,180,255},   sx + (facingRight ? 16 : 6), sy + 6, 4, 4);

    // Legs
    fr(r, Pal::KOOPA_SKIN, sx,     sy + 26, 8, 12);
    fr(r, Pal::KOOPA_SKIN, sx + 18,sy + 26, 8, 12);
    if (frame == 1) {
        fr(r, Pal::KOOPA_SHELL, sx,    sy + 26, 8, 12);
        fr(r, Pal::KOOPA_SKIN, sx - 2, sy + 24, 8, 14);
    }
}

// ── Collectible coin ──────────────────────────────────────────────────────────
void DrawCoinEntity(SDL_Renderer* r, int sx, int sy, float t) {
    // Spinning coin: animate width
    float spin = std::fabs(std::sin(t * 8.f));
    int w = (int)(20.f * spin) + 2;
    int cx = sx + 14 - w/2;
    fr(r, Pal::COIN_YELLOW, cx,     sy + 4,  w, 22);
    fr(r, {200,160,0,255},  cx + 2, sy + 6,  w > 4 ? w-4 : 0, 18);
}

void DrawCoinPop(SDL_Renderer* r, int sx, int sy, float t) {
    DrawCoinEntity(r, sx, sy, t);
}

// ── Power-up items ────────────────────────────────────────────────────────────
void DrawMushroom(SDL_Renderer* r, int sx, int sy) {
    // Cap
    fr(r, Pal::MUSHROOM_RED, sx + 2,  sy,      24, 16);
    fr(r, Pal::MUSHROOM_RED, sx,      sy + 6,  28, 12);
    // White dots
    fr(r, Pal::MUSHROOM_WHT, sx + 4,  sy + 2,  6, 6);
    fr(r, Pal::MUSHROOM_WHT, sx + 18, sy + 2,  6, 6);
    fr(r, Pal::MUSHROOM_WHT, sx + 12, sy + 8,  4, 4);
    // Stem
    fr(r, Pal::MUSHROOM_STM, sx + 4,  sy + 18, 20, 10);
}

void DrawFireFlower(SDL_Renderer* r, int sx, int sy, float t) {
    // Alternating colors
    SDL_Color petCol = ((int)(t * 6.f) % 2 == 0)
                     ? SDL_Color{255, 80,  0, 255}
                     : SDL_Color{255, 220, 0, 255};
    // Stem
    fr(r, {0,180,0,255}, sx + 12, sy + 16, 4, 12);
    // Petals
    fr(r, petCol, sx + 8,  sy,      14, 14);
    fr(r, petCol, sx + 4,  sy + 4,  8,  8);
    fr(r, petCol, sx + 16, sy + 4,  8,  8);
    // Center
    fr(r, Pal::WHITE, sx + 10, sy + 4, 8, 8);
}

void DrawStar(SDL_Renderer* r, int sx, int sy, float t) {
    SDL_Color col = Pal::STAR_YELLOW;
    if ((int)(t * 10.f) % 2) col = {255, 255, 255, 255};
    // Five-point star approximation
    fr(r, col, sx + 10, sy,      8,  28);
    fr(r, col, sx,      sy + 8,  28,  8);
    fr(r, col, sx + 4,  sy + 4,  20, 20);
}
