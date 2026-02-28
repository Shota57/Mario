#pragma once
#include "TileType.h"
#include "Constants.h"
#include <vector>

// ── Enemy spawn descriptor ────────────────────────────────────────────────────
struct EnemySpawn {
    enum class Type { GOOMBA, KOOPA_GREEN };
    float x, y;   // world pixels (top-left of entity)
    Type  type;
};

// ── Mutable tile grid (modified at runtime when blocks are hit) ───────────────
extern TileType g_Grid[LEVEL_ROWS][LEVEL_COLS];

// ── Enemy spawn list ──────────────────────────────────────────────────────────
extern const std::vector<EnemySpawn> g_EnemySpawns;

// Call once before the game starts to populate g_Grid
void InitLevelData();
