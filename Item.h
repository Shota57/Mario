#pragma once
#include "Vec2.h"
#include "Constants.h"
#include <SDL.h>

class Tilemap;
class Camera;

enum class ItemType {
    MUSHROOM,
    FIRE_FLOWER,
    STAR,
    COIN_POP,    // coin that pops out of a ? block (not collectible by walking)
};

enum class ItemState {
    SPAWNING,    // rising out of block
    ACTIVE,      // on the ground / moving
    COLLECTED,
};

class Item {
public:
    void init(ItemType type, float worldX, float worldY);
    void update(float dt, Tilemap& map);
    void draw(SDL_Renderer* r, const Camera& cam) const;

    void collect();

    FRect getBounds() const;
    bool  isDone()    const;   // can be removed from list

    Vec2      pos;
    Vec2      vel;
    ItemType  type;
    ItemState state      = ItemState::SPAWNING;
    float     animTimer  = 0.f;
    bool      onGround   = false;

private:
    float m_stateTimer = 0.f;
    float m_spawnTargetY = 0.f;   // Y where spawning ends

    void resolveCollisionX(Tilemap& map);
    void resolveCollisionY(Tilemap& map);
};
