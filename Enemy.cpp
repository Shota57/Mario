#include "Enemy.h"
#include "Tilemap.h"
#include "Camera.h"
#include "Sprites.h"
#include <algorithm>
#include <cmath>

static const float GOOMBA_W = 28.f;
static const float GOOMBA_H = 28.f;
static const float KOOPA_W  = 26.f;
static const float KOOPA_H  = 38.f;
static const float GOOMBA_SPEED  = 60.f;
static const float KOOPA_SPEED   = 55.f;
static const float SHELL_SPEED   = 240.f;
static const float STOMP_DIE_TIME = 0.5f;
static const float ACTIVATE_DIST  = SCREEN_W + 2 * TILE_SIZE;

FRect Enemy::getBounds() const {
    float w = (type == EnemyType::GOOMBA) ? GOOMBA_W : KOOPA_W;
    float h = (type == EnemyType::GOOMBA) ? GOOMBA_H : KOOPA_H;
    if (state == EnemyState::SHELL_IDLE || state == EnemyState::SHELL_MOVING)
        h = 26.f;
    return FRect(pos.x, pos.y, w, h);
}

void Enemy::init(EnemyType t, float spawnX, float spawnY) {
    type         = t;
    pos.x        = spawnX;
    pos.y        = spawnY;
    vel.x        = -(t == EnemyType::GOOMBA ? GOOMBA_SPEED : KOOPA_SPEED);
    vel.y        = 0.f;
    state        = EnemyState::WALKING;
    facingRight  = false;
    onGround     = false;
    animTimer    = 0.f;
    m_active     = false;
    m_spawnX     = spawnX;
    m_stateTimer = 0.f;
}

void Enemy::checkActivation(float cameraX) {
    if (!m_active) {
        if (pos.x < cameraX + SCREEN_W + TILE_SIZE * 2)
            m_active = true;
    }
}

void Enemy::stomp() {
    if (type == EnemyType::GOOMBA) {
        state        = EnemyState::STOMPED;
        vel.x        = 0.f;
        vel.y        = 0.f;
        m_stateTimer = 0.f;
    } else {
        // Koopa
        if (state == EnemyState::WALKING) {
            state        = EnemyState::SHELL_IDLE;
            vel.x        = 0.f;
            vel.y        = 0.f;
            m_stateTimer = 0.f;
            pos.y       += KOOPA_H - 26.f;   // align shell bottom to ground
        } else if (state == EnemyState::SHELL_IDLE) {
            // Stomping idle shell – kick it away
            kickShell(true);
        }
    }
}

void Enemy::kickShell(bool fromLeft) {
    state = EnemyState::SHELL_MOVING;
    vel.x = fromLeft ? SHELL_SPEED : -SHELL_SPEED;
    facingRight = fromLeft;
    m_stateTimer = 0.f;
}

void Enemy::resolveCollisionX(Tilemap& map) {
    FRect b  = getBounds();
    int   r0 = (int)(b.top()    / TILE_SIZE);
    int   r1 = (int)((b.bottom() - 1.f) / TILE_SIZE);

    if (vel.x > 0.f) {
        int col = (int)(b.right() / TILE_SIZE);
        for (int r = r0; r <= r1; r++) {
            if (map.isSolid(col, r)) {
                pos.x   = col * TILE_SIZE - b.w;
                vel.x   = -vel.x;
                facingRight = !facingRight;
                break;
            }
        }
    } else if (vel.x < 0.f) {
        int col = (int)((b.left() - 1.f) / TILE_SIZE);
        for (int r = r0; r <= r1; r++) {
            if (map.isSolid(col, r)) {
                pos.x   = (col + 1) * TILE_SIZE;
                vel.x   = -vel.x;
                facingRight = !facingRight;
                break;
            }
        }
    }
}

void Enemy::resolveCollisionY(Tilemap& map) {
    FRect b = getBounds();
    onGround = false;

    if (vel.y >= 0.f) {
        int row  = (int)(b.bottom() / TILE_SIZE);
        int c0   = (int)(b.left()  / TILE_SIZE);
        int c1   = (int)((b.right() - 1.f) / TILE_SIZE);
        for (int c = c0; c <= c1; c++) {
            if (map.isSolid(c, row)) {
                pos.y    = row * TILE_SIZE - b.h;
                vel.y    = 0.f;
                onGround = true;
                break;
            }
        }
    }
    // Enemies don't bounce off ceiling
}

void Enemy::update(float dt, Tilemap& map) {
    if (!m_active || state == EnemyState::DEAD) return;

    animTimer    += dt;
    m_stateTimer += dt;

    // ── Stomped (Goomba squish) ────────────────────────────────────────────────
    if (state == EnemyState::STOMPED) {
        if (m_stateTimer > STOMP_DIE_TIME)
            state = EnemyState::DEAD;
        return;
    }

    // ── Dying (knocked off-screen) ────────────────────────────────────────────
    if (state == EnemyState::DYING) {
        vel.y += GRAVITY * dt;
        pos.y += vel.y * dt;
        if (pos.y > LEVEL_PIXEL_H + TILE_SIZE)
            state = EnemyState::DEAD;
        return;
    }

    // ── Gravity ───────────────────────────────────────────────────────────────
    vel.y += GRAVITY * dt;
    if (vel.y > MAX_FALL_SPEED) vel.y = MAX_FALL_SPEED;

    // ── Move X ────────────────────────────────────────────────────────────────
    pos.x += vel.x * dt;
    resolveCollisionX(map);

    // ── Move Y ────────────────────────────────────────────────────────────────
    pos.y += vel.y * dt;
    resolveCollisionY(map);

    // ── Turn at ledge edges ───────────────────────────────────────────────────
    if (onGround && (state == EnemyState::WALKING || state == EnemyState::SHELL_MOVING)) {
        FRect b   = getBounds();
        int   row = (int)((b.bottom() + 2.f) / TILE_SIZE);  // one pixel below feet
        // Probe the tile just ahead of the foot edge
        int   probeCol = (vel.x > 0)
                         ? (int)((b.right() + 1.f) / TILE_SIZE)
                         : (int)((b.left()  - 1.f) / TILE_SIZE);
        if (!map.isSolid(probeCol, row) && state == EnemyState::WALKING) {
            vel.x       = -vel.x;
            facingRight = !facingRight;
        }
    }

    // ── Shell: kill off-screen or hit wall ────────────────────────────────────
    if (state == EnemyState::SHELL_IDLE && m_stateTimer > 5.f) {
        // Auto-kick after sitting 5 s
        kickShell(true);
    }

    // Keep enemy above death pit
    if (pos.y > LEVEL_PIXEL_H + TILE_SIZE * 2)
        state = EnemyState::DEAD;
}

void Enemy::draw(SDL_Renderer* r, const Camera& cam) const {
    if (!m_active || state == EnemyState::DEAD) return;

    FRect b  = getBounds();
    int   sx = cam.toScreenX(b.x);
    int   sy = cam.toScreenY(b.y);
    if (sx > SCREEN_W + TILE_SIZE || sx < -TILE_SIZE * 2) return;

    if (type == EnemyType::GOOMBA)
        DrawGoomba(r, sx, sy, facingRight, state, animTimer);
    else
        DrawKoopa(r, sx, sy, facingRight, state, animTimer);
}
