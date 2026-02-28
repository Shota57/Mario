#include "Tilemap.h"
#include "LevelData.h"
#include <cstring>
#include <algorithm>

void Tilemap::load() {
    memcpy(m_grid, g_Grid, sizeof(m_grid));
    m_anims.clear();
}

TileType Tilemap::getTile(int col, int row) const {
    if (!inBounds(col, row)) return TileType::EMPTY;
    return m_grid[row][col];
}

void Tilemap::setTile(int col, int row, TileType t) {
    if (inBounds(col, row)) m_grid[row][col] = t;
}

bool Tilemap::isSolid(int col, int row) const {
    return ::isSolid(getTile(col, row));
}

bool Tilemap::inBounds(int col, int row) const {
    return col >= 0 && col < LEVEL_COLS && row >= 0 && row < LEVEL_ROWS;
}

bool Tilemap::triggerBlockBump(int col, int row) {
    TileType t = getTile(col, row);
    if (t == TileType::EMPTY) return false;

    // Check if already animating this block
    for (auto& a : m_anims)
        if (a.col == col && a.row == row) return false;

    BlockAnim a;
    a.col     = col;
    a.row     = row;
    a.offsetY = 0.f;
    a.vel     = -220.f;   // initial upward velocity
    a.done    = false;
    m_anims.push_back(a);
    return true;
}

void Tilemap::update(float dt) {
    const float BUMP_GRAVITY = 1200.f;

    for (auto& a : m_anims) {
        if (a.done) continue;
        a.vel     += BUMP_GRAVITY * dt;
        a.offsetY += a.vel * dt;
        if (a.offsetY >= 0.f) {
            a.offsetY = 0.f;
            a.vel     = 0.f;
            a.done    = true;
        }
    }

    m_anims.erase(
        std::remove_if(m_anims.begin(), m_anims.end(),
                       [](const BlockAnim& a) { return a.done; }),
        m_anims.end());
}
