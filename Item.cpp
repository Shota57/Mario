#include "Item.h"
#include "Tilemap.h"
#include "Camera.h"
#include "Sprites.h"
#include <algorithm>

static const float ITEM_W          = 28.f;
static const float ITEM_H          = 28.f;
static const float MUSHROOM_SPEED  = 100.f;
static const float SPAWN_RISE_PX   = (float)TILE_SIZE;   // rise one full tile
static const float COIN_POP_RISE   = 80.f;
static const float COIN_POP_TIME   = 0.55f;

FRect Item::getBounds() const {
    return FRect(pos.x, pos.y, ITEM_W, ITEM_H);
}

void Item::init(ItemType t, float wx, float wy) {
    type         = t;
    pos.x        = wx;
    pos.y        = wy;
    vel          = {0.f, 0.f};
    state        = ItemState::SPAWNING;
    animTimer    = 0.f;
    onGround     = false;
    m_stateTimer = 0.f;
    m_spawnTargetY = wy - SPAWN_RISE_PX;

    if (t == ItemType::MUSHROOM) {
        vel.x = MUSHROOM_SPEED;
    }
    if (t == ItemType::COIN_POP) {
        vel.y = -COIN_POP_RISE * 4.f;
    }
}

bool Item::isDone() const {
    return state == ItemState::COLLECTED && m_stateTimer > 0.4f;
}

void Item::collect() {
    if (state != ItemState::COLLECTED) {
        state        = ItemState::COLLECTED;
        m_stateTimer = 0.f;
    }
}

void Item::resolveCollisionX(Tilemap& map) {
    FRect b  = getBounds();
    int   r0 = (int)(b.top()    / TILE_SIZE);
    int   r1 = (int)((b.bottom() - 1.f) / TILE_SIZE);

    if (vel.x > 0.f) {
        int col = (int)(b.right() / TILE_SIZE);
        for (int r = r0; r <= r1; r++) {
            if (map.isSolid(col, r)) { pos.x = col * TILE_SIZE - b.w; vel.x = -vel.x; return; }
        }
    } else if (vel.x < 0.f) {
        int col = (int)((b.left() - 1.f) / TILE_SIZE);
        for (int r = r0; r <= r1; r++) {
            if (map.isSolid(col, r)) { pos.x = (col + 1) * TILE_SIZE; vel.x = -vel.x; return; }
        }
    }
}

void Item::resolveCollisionY(Tilemap& map) {
    FRect b  = getBounds();
    onGround = false;

    if (vel.y > 0.f) {
        int row = (int)(b.bottom() / TILE_SIZE);
        int c0  = (int)(b.left()  / TILE_SIZE);
        int c1  = (int)((b.right() - 1.f) / TILE_SIZE);
        for (int c = c0; c <= c1; c++) {
            if (map.isSolid(c, row)) {
                pos.y    = row * TILE_SIZE - b.h;
                vel.y    = 0.f;
                onGround = true;
                return;
            }
        }
    } else if (vel.y < 0.f) {
        int row = (int)((b.top() - 1.f) / TILE_SIZE);
        int c0  = (int)(b.left()  / TILE_SIZE);
        int c1  = (int)((b.right() - 1.f) / TILE_SIZE);
        for (int c = c0; c <= c1; c++) {
            if (map.isSolid(c, row)) {
                pos.y = (row + 1) * TILE_SIZE;
                vel.y = 0.f;
                return;
            }
        }
    }
}

void Item::update(float dt, Tilemap& map) {
    animTimer    += dt;
    m_stateTimer += dt;

    if (state == ItemState::COLLECTED) return;

    // ── Coin pop: simple arc, no physics ──────────────────────────────────────
    if (type == ItemType::COIN_POP) {
        if (state == ItemState::SPAWNING) {
            vel.y   += 900.f * dt;
            pos.y   += vel.y * dt;
            if (m_stateTimer > COIN_POP_TIME) collect();
        }
        return;
    }

    // ── Spawning: rise out of block ───────────────────────────────────────────
    if (state == ItemState::SPAWNING) {
        pos.y -= 80.f * dt;
        if (pos.y <= m_spawnTargetY) {
            pos.y = m_spawnTargetY;
            state = ItemState::ACTIVE;
            m_stateTimer = 0.f;
        }
        return;
    }

    // ── Active ────────────────────────────────────────────────────────────────
    // Gravity
    if (type == ItemType::MUSHROOM || type == ItemType::STAR) {
        vel.y += GRAVITY * dt;
        if (vel.y > MAX_FALL_SPEED) vel.y = MAX_FALL_SPEED;
    }

    // Star bounces
    if (type == ItemType::STAR && onGround) {
        vel.y = -350.f;
        vel.x = (vel.x > 0) ? 120.f : -120.f;
    }

    pos.x += vel.x * dt;
    resolveCollisionX(map);
    pos.y += vel.y * dt;
    resolveCollisionY(map);

    // Fire flower stays in place (no movement)
    if (type == ItemType::FIRE_FLOWER) {
        vel.x = 0.f;
        vel.y = 0.f;
    }

    // Kill off-screen items
    if (pos.y > LEVEL_PIXEL_H + TILE_SIZE * 2) collect();
}

void Item::draw(SDL_Renderer* r, const Camera& cam) const {
    if (state == ItemState::COLLECTED) return;

    int sx = cam.toScreenX(pos.x);
    int sy = cam.toScreenY(pos.y);
    if (sx > SCREEN_W + TILE_SIZE || sx < -TILE_SIZE * 2) return;

    switch (type) {
    case ItemType::MUSHROOM:    DrawMushroom(r, sx, sy);                break;
    case ItemType::FIRE_FLOWER: DrawFireFlower(r, sx, sy, animTimer);   break;
    case ItemType::STAR:        DrawStar(r, sx, sy, animTimer);         break;
    case ItemType::COIN_POP:    DrawCoinPop(r, sx, sy, animTimer);      break;
    }
}
