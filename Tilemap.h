#pragma once
#include "TileType.h"
#include "Constants.h"
#include "Vec2.h"
#include <vector>

// An animated block bump (? block or brick bounce)
struct BlockAnim {
    int   col, row;
    float offsetY;   // current visual Y offset (starts negative, returns to 0)
    float vel;       // current velocity
    bool  done;
};

class Tilemap {
public:
    void load();   // copies g_Grid into local working copy

    TileType getTile(int col, int row) const;
    void     setTile(int col, int row, TileType t);
    bool     isSolid(int col, int row) const;
    bool     inBounds(int col, int row) const;

    // Returns true if the tile was actually a block (not empty)
    bool triggerBlockBump(int col, int row);

    void update(float dt);

    const std::vector<BlockAnim>& getAnimatedBlocks() const { return m_anims; }

private:
    TileType             m_grid[LEVEL_ROWS][LEVEL_COLS]{};
    std::vector<BlockAnim> m_anims;
};
