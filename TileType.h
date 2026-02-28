#pragma once
#include <cstdint>

enum class TileType : uint8_t {
    EMPTY = 0,
    GROUND,
    BRICK,
    BRICK_USED,          // brick that was broken (temporarily before removal)
    QUESTION_COIN,       // ? block containing a coin
    QUESTION_MUSHROOM,   // ? block containing a mushroom (1st hit only)
    QUESTION_STAR,       // ? block containing a star
    QUESTION_USED,       // ? block after item has been taken
    PIPE_TOP_L,
    PIPE_TOP_R,
    PIPE_BODY_L,
    PIPE_BODY_R,
    STEP,                // solid staircase block
    COIN,                // floating collectible coin
    FLAG_POLE,           // flagpole column (visual only, handled as entity)
    CASTLE_BLOCK,        // end-castle wall block
};

inline bool isSolid(TileType t) {
    switch (t) {
    case TileType::GROUND:
    case TileType::BRICK:
    case TileType::QUESTION_COIN:
    case TileType::QUESTION_MUSHROOM:
    case TileType::QUESTION_STAR:
    case TileType::QUESTION_USED:
    case TileType::PIPE_TOP_L:
    case TileType::PIPE_TOP_R:
    case TileType::PIPE_BODY_L:
    case TileType::PIPE_BODY_R:
    case TileType::STEP:
    case TileType::CASTLE_BLOCK:
        return true;
    default:
        return false;
    }
}

inline bool isQuestionBlock(TileType t) {
    return t == TileType::QUESTION_COIN   ||
           t == TileType::QUESTION_MUSHROOM ||
           t == TileType::QUESTION_STAR;
}

inline bool isBrick(TileType t) {
    return t == TileType::BRICK;
}
