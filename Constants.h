#pragma once

// ── Screen ──────────────────────────────────────────────────────────────────
constexpr int SCREEN_W    = 768;
constexpr int SCREEN_H    = 480;
constexpr int TILE_SIZE   = 32;   // 2× NES scale (16 → 32)
constexpr int TARGET_FPS  = 60;

// ── Level dimensions ────────────────────────────────────────────────────────
constexpr int LEVEL_COLS       = 214;
constexpr int LEVEL_ROWS       = 15;
constexpr int LEVEL_PIXEL_W    = LEVEL_COLS * TILE_SIZE;
constexpr int LEVEL_PIXEL_H    = LEVEL_ROWS * TILE_SIZE;

// ── Physics ──────────────────────────────────────────────────────────────────
constexpr float GRAVITY         = 1500.f;   // px/s²
constexpr float LOW_JUMP_GRAV   = 3500.f;   // gravity when jump released mid-air
constexpr float MAX_FALL_SPEED  = 700.f;    // px/s
constexpr float WALK_ACCEL      = 600.f;
constexpr float RUN_ACCEL       = 900.f;
constexpr float WALK_SPEED      = 160.f;
constexpr float RUN_SPEED       = 260.f;
constexpr float FRICTION        = 700.f;
constexpr float JUMP_VEL        = -530.f;   // initial jump velocity (negative = up)
constexpr float JUMP_HOLD_TIME  = 0.32f;    // max seconds to hold jump for full height

// ── Mario hitbox (relative to entity pos = top-left) ─────────────────────────
constexpr float MARIO_SMALL_W   = 24.f;
constexpr float MARIO_SMALL_H   = 28.f;
constexpr float MARIO_SUPER_W   = 24.f;
constexpr float MARIO_SUPER_H   = 56.f;
constexpr float MARIO_HB_XOFF   = 4.f;    // offset from entity left edge to hitbox

// ── Game rules ───────────────────────────────────────────────────────────────
constexpr int   INITIAL_LIVES      = 3;
constexpr float TIME_LIMIT         = 400.f;
constexpr float INVINCIBLE_TIME    = 2.2f;
constexpr float DEATH_ANIM_TIME    = 3.0f;
constexpr float RESPAWN_DELAY      = 1.5f;

// ── Scores ───────────────────────────────────────────────────────────────────
constexpr int SCORE_COIN            = 200;
constexpr int SCORE_GOOMBA_STOMP    = 100;
constexpr int SCORE_KOOPA_STOMP     = 100;
constexpr int SCORE_BLOCK_COIN      = 200;
constexpr int SCORE_MUSHROOM        = 1000;
constexpr int SCORE_STAR            = 1000;
constexpr int SCORE_FLAG_200        = 200;
constexpr int SCORE_FLAG_500        = 500;
constexpr int SCORE_FLAG_800        = 800;
constexpr int SCORE_FLAG_2000       = 2000;
constexpr int SCORE_FLAG_5000       = 5000;

// ── Flagpole ─────────────────────────────────────────────────────────────────
constexpr int   FLAGPOLE_COL        = 198;
constexpr int   FLAGPOLE_TOP_ROW    = 2;
constexpr int   FLAGPOLE_BOT_ROW    = 12;
constexpr float FLAG_SLIDE_SPEED    = 150.f;
constexpr float WIN_WALK_DURATION   = 3.0f;
