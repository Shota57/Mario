#include "LevelData.h"
#include <cstring>

TileType g_Grid[LEVEL_ROWS][LEVEL_COLS]{};

// ── Helpers ───────────────────────────────────────────────────────────────────
static void S(int c, int r, TileType t) {
    if (c >= 0 && c < LEVEL_COLS && r >= 0 && r < LEVEL_ROWS)
        g_Grid[r][c] = t;
}
static void Pipe(int col, int topRow, int height) {
    S(col,   topRow, TileType::PIPE_TOP_L);
    S(col+1, topRow, TileType::PIPE_TOP_R);
    for (int r = topRow + 1; r < topRow + height; r++) {
        S(col,   r, TileType::PIPE_BODY_L);
        S(col+1, r, TileType::PIPE_BODY_R);
    }
}
static void Steps(int startCol, int startRow, int count, bool ascending) {
    // ascending=true: each new column adds one more block downward
    for (int i = 0; i < count; i++) {
        int col   = startCol + i;
        int depth = ascending ? (i + 1) : (count - i);
        for (int j = 0; j < depth; j++)
            S(col, startRow + j, TileType::STEP);
    }
}

// ── Enemy spawn list ──────────────────────────────────────────────────────────
static float TX(int col) { return col * TILE_SIZE + 0.f; }
static float TY(int row) { return row * TILE_SIZE + 0.f; }

const std::vector<EnemySpawn> g_EnemySpawns = {
    // Section 1 – two goombas walking toward start
    { TX(22), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(23), TY(12), EnemySpawn::Type::GOOMBA },
    // After pipe 1
    { TX(36), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(37), TY(12), EnemySpawn::Type::GOOMBA },
    // Green Koopa near pipe 2
    { TX(43), TY(12), EnemySpawn::Type::KOOPA_GREEN },
    // After pipe 3/4
    { TX(62), TY(12), EnemySpawn::Type::GOOMBA },
    // Brick section
    { TX(78), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(83), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(84), TY(12), EnemySpawn::Type::GOOMBA },
    // Second Koopa
    { TX(92), TY(12), EnemySpawn::Type::KOOPA_GREEN },
    // Mid-level goombas
    { TX(100), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(101), TY(12), EnemySpawn::Type::GOOMBA },
    // Late-level
    { TX(148), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(149), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(162), TY(12), EnemySpawn::Type::GOOMBA },
    { TX(163), TY(12), EnemySpawn::Type::GOOMBA },
};

// ── World 1-1 tile layout ─────────────────────────────────────────────────────
void InitLevelData() {
    memset(g_Grid, 0, sizeof(g_Grid));

    // ── Ground (rows 13-14, full width) ──────────────────────────────────────
    for (int c = 0; c < LEVEL_COLS; c++) {
        g_Grid[13][c] = TileType::GROUND;
        g_Grid[14][c] = TileType::GROUND;
    }

    // ── Section 1: first ? blocks ─────────────────────────────────────────────
    S(16, 9, TileType::QUESTION_MUSHROOM);   // mushroom block
    S(20, 9, TileType::BRICK);
    S(21, 9, TileType::QUESTION_COIN);
    S(22, 9, TileType::BRICK);
    S(23, 5, TileType::QUESTION_COIN);       // high staggered block
    S(24, 9, TileType::QUESTION_COIN);
    S(25, 9, TileType::BRICK);

    // ── Pipes ─────────────────────────────────────────────────────────────────
    Pipe(28, 11, 2);    // pipe 1 – 2 tall
    Pipe(38, 11, 2);    // pipe 2 – 2 tall
    Pipe(46, 10, 3);    // pipe 3 – 3 tall
    Pipe(57,  9, 4);    // pipe 4 – 4 tall (warp pipe)

    // ── Floating coins ────────────────────────────────────────────────────────
    for (int c = 77; c <= 80; c++) S(c, 3, TileType::COIN);

    // ── Brick / ? block platform ──────────────────────────────────────────────
    S(78,  9, TileType::BRICK);
    S(79,  9, TileType::QUESTION_COIN);
    S(80,  9, TileType::BRICK);
    S(81,  9, TileType::BRICK);
    S(82,  9, TileType::BRICK);
    S(83,  9, TileType::QUESTION_COIN);
    S(84,  9, TileType::BRICK);

    // ── High brick row ────────────────────────────────────────────────────────
    for (int c = 91; c <= 96; c++) S(c, 5, TileType::BRICK);

    // ── More coins ────────────────────────────────────────────────────────────
    for (int c = 91; c <= 93; c++) S(c, 3, TileType::COIN);

    // ── Second brick cluster ──────────────────────────────────────────────────
    S(100, 9, TileType::BRICK);
    S(101, 9, TileType::QUESTION_COIN);
    S(102, 9, TileType::BRICK);

    // ── Another pipe after open section ──────────────────────────────────────
    Pipe(118, 10, 3);

    // ── High bricks again ────────────────────────────────────────────────────
    for (int c = 128; c <= 131; c++) S(c, 5, TileType::BRICK);
    S(130, 5, TileType::QUESTION_STAR);      // star inside a brick gap

    // ── Third brick row ───────────────────────────────────────────────────────
    S(133, 9, TileType::BRICK);
    S(134, 9, TileType::QUESTION_COIN);
    S(135, 9, TileType::BRICK);
    S(136, 9, TileType::BRICK);

    // ── More high coins ───────────────────────────────────────────────────────
    for (int c = 128; c <= 130; c++) S(c, 3, TileType::COIN);

    // ── Another pipe (late level) ─────────────────────────────────────────────
    Pipe(161, 10, 3);

    // ── Pre-staircase goombas area: no special tiles ──────────────────────────

    // ── Double staircase section (cols 178-188) ───────────────────────────────
    // Left staircase: descends left-to-right (1 to 4 blocks tall going down)
    for (int i = 0; i < 4; i++) {
        int col = 178 + i;
        for (int j = 0; j <= i; j++)
            S(col, 12 - j, TileType::STEP);
    }
    // Small gap at col 182-183 (ground still there, but step blocks absent)

    // Right staircase: ascending left-to-right (4 to 1 blocks tall)
    for (int i = 0; i < 4; i++) {
        int col   = 184 + i;
        int depth = 4 - i;
        for (int j = 0; j < depth; j++)
            S(col, 12 - j, TileType::STEP);
    }

    // ── Final ascending staircase to flagpole (cols 189-196) ─────────────────
    // 8 steps, each column one step taller
    for (int i = 0; i < 8; i++) {
        int col = 189 + i;
        for (int j = 0; j <= i; j++)
            S(col, 12 - j, TileType::STEP);
    }

    // ── Flagpole column (visual marker only – entity is separate) ────────────
    for (int r = FLAGPOLE_TOP_ROW; r <= FLAGPOLE_BOT_ROW; r++)
        S(FLAGPOLE_COL, r, TileType::FLAG_POLE);

    // ── Castle (cols 200-207, rows 8-12) ─────────────────────────────────────
    for (int r = 9; r <= 12; r++)
        for (int c = 200; c <= 207; c++)
            S(c, r, TileType::CASTLE_BLOCK);
    // Battlements (every other column at row 8)
    for (int c = 200; c <= 207; c += 2)
        S(c, 8, TileType::CASTLE_BLOCK);
    // Castle windows
    S(201, 11, TileType::EMPTY);
    S(205, 11, TileType::EMPTY);
    // Castle door arch (replace lower wall with empty)
    S(203, 10, TileType::EMPTY);
    S(203, 11, TileType::EMPTY);
    S(203, 12, TileType::EMPTY);
}
