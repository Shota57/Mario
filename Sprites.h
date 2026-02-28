#pragma once
#include "TileType.h"
#include "Player.h"
#include "Enemy.h"
#include "Item.h"
#include "Particle.h"
#include "Camera.h"
#include <SDL.h>

// ── Color palette (NES-approximate) ──────────────────────────────────────────
namespace Pal {
    constexpr SDL_Color SKY          = {100, 148, 255, 255};
    constexpr SDL_Color GROUND       = {172,  68,   0, 255};
    constexpr SDL_Color GROUND_TOP   = {228,  92,  16, 255};
    constexpr SDL_Color BRICK        = {200,  76,  12, 255};
    constexpr SDL_Color BRICK_LINE   = {124,  44,   0, 255};
    constexpr SDL_Color QUESTION     = {252, 188,   0, 255};
    constexpr SDL_Color QUESTION_SYM = {200, 148,   0, 255};
    constexpr SDL_Color USED_BLOCK   = {156,  96,  36, 255};
    constexpr SDL_Color PIPE_GREEN   = {  0, 172,   0, 255};
    constexpr SDL_Color PIPE_DARK    = {  0, 100,   0, 255};
    constexpr SDL_Color PIPE_LIGHT   = {  0, 220,   0, 255};
    constexpr SDL_Color MARIO_RED    = {188,  40,   0, 255};
    constexpr SDL_Color MARIO_SKIN   = {252, 188, 148, 255};
    constexpr SDL_Color MARIO_BLUE   = {  0,   0, 188, 255};
    constexpr SDL_Color MARIO_BROWN  = { 80,  48,   0, 255};
    constexpr SDL_Color GOOMBA_BODY  = {172, 112,  36, 255};
    constexpr SDL_Color GOOMBA_FEET  = {100,  52,   0, 255};
    constexpr SDL_Color GOOMBA_EYES  = {  0,   0,   0, 255};
    constexpr SDL_Color KOOPA_SHELL  = { 60, 160,  60, 255};
    constexpr SDL_Color KOOPA_SKIN   = {220, 240, 100, 255};
    constexpr SDL_Color COIN_YELLOW  = {252, 200,   0, 255};
    constexpr SDL_Color MUSHROOM_RED = {220,  48,   0, 255};
    constexpr SDL_Color MUSHROOM_WHT = {252, 252, 252, 255};
    constexpr SDL_Color MUSHROOM_STM = {252, 220, 148, 255};
    constexpr SDL_Color STAR_YELLOW  = {255, 220,   0, 255};
    constexpr SDL_Color FLAG_GRAY    = {140, 140, 140, 255};
    constexpr SDL_Color FLAG_GREEN   = {  0, 164,   0, 255};
    constexpr SDL_Color CASTLE_WALL  = {164, 108,  48, 255};
    constexpr SDL_Color CASTLE_DARK  = {100,  56,   0, 255};
    constexpr SDL_Color WHITE        = {252, 252, 252, 255};
    constexpr SDL_Color BLACK        = {  0,   0,   0, 255};
}

// ── Tile drawing ─────────────────────────────────────────────────────────────
void DrawTile(SDL_Renderer* r, TileType type, int sx, int sy,
              int sz = TILE_SIZE, float bumpOffsetY = 0.f);

// ── Entity drawing ────────────────────────────────────────────────────────────
void DrawMario(SDL_Renderer* r, int sx, int sy,
               bool facingRight, PlayerState state, MarioSize size,
               float animTimer, bool flash);

void DrawGoomba(SDL_Renderer* r, int sx, int sy,
                bool facingRight, EnemyState state, float animTimer);

void DrawKoopa(SDL_Renderer* r, int sx, int sy,
               bool facingRight, EnemyState state, float animTimer);

void DrawMushroom(SDL_Renderer* r, int sx, int sy);
void DrawFireFlower(SDL_Renderer* r, int sx, int sy, float t);
void DrawStar(SDL_Renderer* r, int sx, int sy, float t);
void DrawCoinEntity(SDL_Renderer* r, int sx, int sy, float t);  // collectible coin
void DrawCoinPop(SDL_Renderer* r, int sx, int sy, float t);      // rising coin from block

// ── Background scenery ────────────────────────────────────────────────────────
void DrawBackground(SDL_Renderer* r, float cameraX);

// ── Flag / castle ─────────────────────────────────────────────────────────────
void DrawFlagPole(SDL_Renderer* r, int sx, int topSY, int botSY);
void DrawFlag(SDL_Renderer* r, int sx, int sy);
void DrawCastle(SDL_Renderer* r, int sx, int sy);

// ── HUD bitmap font ───────────────────────────────────────────────────────────
void DrawChar(SDL_Renderer* r, char c, int x, int y, int scale, SDL_Color col);
void DrawString(SDL_Renderer* r, const char* s, int x, int y, int scale, SDL_Color col);
void DrawInt(SDL_Renderer* r, int n, int x, int y, int scale, SDL_Color col, int minDigits = 1);
