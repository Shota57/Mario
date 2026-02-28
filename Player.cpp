#include "Player.h"
#include "Tilemap.h"
#include "Camera.h"
#include "Enemy.h"
#include "Item.h"
#include "Particle.h"
#include "Sprites.h"
#include "Constants.h"
#include <cmath>
#include <algorithm>

// ── Hitbox helpers ─────────────────────────────────────────────────────────────
float Player::hitboxW() const { return (size == MarioSize::SMALL) ? MARIO_SMALL_W : MARIO_SUPER_W; }
float Player::hitboxH() const { return (size == MarioSize::SMALL) ? MARIO_SMALL_H : MARIO_SUPER_H; }

FRect Player::getBounds() const {
    return FRect(pos.x + MARIO_HB_XOFF, pos.y, hitboxW(), hitboxH());
}

void Player::reset(bool fullReset) {
    pos         = {3.f * TILE_SIZE, 12.f * TILE_SIZE - MARIO_SMALL_H};
    vel         = {0.f, 0.f};
    onGround    = false;
    facingRight = true;
    isDead      = false;
    isWin       = false;
    state       = PlayerState::IDLE;
    animTimer   = 0.f;
    animFrame   = 0;
    stateTimer  = 0.f;
    m_invTimer  = 0.f;
    m_starTimer = 0.f;
    starActive  = false;
    m_jumpHeldTimer = 0.f;
    m_jumpHeld  = false;
    if (fullReset) size = MarioSize::SMALL;
}

void Player::setInput(bool left, bool right, bool jump, bool run, bool jumpJustPressed) {
    m_left            = left;
    m_right           = right;
    m_jump            = jump;
    m_run             = run;
    m_jumpJustPressed = jumpJustPressed;
}

// ── Collision helpers ─────────────────────────────────────────────────────────
void Player::resolveCollisionX(Tilemap& map) {
    FRect b  = getBounds();
    int   r0 = (int)(b.top()    / TILE_SIZE);
    int   r1 = (int)((b.bottom() - 1.f) / TILE_SIZE);

    if (vel.x > 0.f) {
        int col = (int)(b.right() / TILE_SIZE);
        for (int r = r0; r <= r1; r++) {
            if (map.isSolid(col, r)) {
                pos.x = col * TILE_SIZE - hitboxW() - MARIO_HB_XOFF;
                vel.x = 0.f;
                return;
            }
        }
    } else if (vel.x < 0.f) {
        int col = (int)((b.left() - 1.f) / TILE_SIZE);
        for (int r = r0; r <= r1; r++) {
            if (map.isSolid(col, r)) {
                pos.x = (col + 1) * TILE_SIZE - MARIO_HB_XOFF;
                vel.x = 0.f;
                return;
            }
        }
    }
}

void Player::resolveCollisionY(Tilemap& map, std::vector<Particle>& particles) {
    FRect b  = getBounds();
    onGround = false;

    if (vel.y > 0.f) {
        // Landing
        int row = (int)(b.bottom() / TILE_SIZE);
        int c0  = (int)(b.left()  / TILE_SIZE);
        int c1  = (int)((b.right() - 1.f) / TILE_SIZE);
        for (int c = c0; c <= c1; c++) {
            if (map.isSolid(c, row)) {
                pos.y    = row * TILE_SIZE - hitboxH();
                vel.y    = 0.f;
                onGround = true;
                return;
            }
        }
    } else if (vel.y < 0.f) {
        // Hitting a block from below
        int row = (int)((b.top() - 1.f) / TILE_SIZE);
        int c0  = (int)(b.left()  / TILE_SIZE);
        int c1  = (int)((b.right() - 1.f) / TILE_SIZE);
        for (int c = c0; c <= c1; c++) {
            TileType t = map.getTile(c, row);
            if (isSolid(t)) {
                pos.y = (row + 1) * TILE_SIZE;
                vel.y = 0.f;
                // Trigger block interaction
                if (onBlockHit) onBlockHit(c, row);
                return;
            }
        }
    }
}

void Player::checkCoinTiles(Tilemap& map, std::vector<Particle>& particles) {
    FRect b  = getBounds();
    int   r0 = (int)(b.top()    / TILE_SIZE);
    int   r1 = (int)(b.bottom() / TILE_SIZE);
    int   c0 = (int)(b.left()   / TILE_SIZE);
    int   c1 = (int)(b.right()  / TILE_SIZE);

    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (map.getTile(c, r) == TileType::COIN) {
                map.setTile(c, r, TileType::EMPTY);
                if (onScore) onScore(SCORE_COIN);
                if (onCoin)  onCoin();
                // spawn coin particle
                particles.push_back(makeCoinRise((float)c * TILE_SIZE, (float)r * TILE_SIZE));
            }
        }
    }
}

void Player::checkFlagpole() {
    if (state == PlayerState::GRAB_FLAG || state == PlayerState::WIN_WALK || isWin) return;

    float cx = pos.x + MARIO_HB_XOFF + hitboxW() * 0.5f;
    float px  = (float)FLAGPOLE_COL * TILE_SIZE + TILE_SIZE * 0.5f;

    if (std::fabs(cx - px) < (float)TILE_SIZE) {
        state = PlayerState::GRAB_FLAG;
        stateTimer = 0.f;
        vel.x      = 0.f;
        // Snap X to pole
        pos.x = px - hitboxW() * 0.5f - MARIO_HB_XOFF;
        if (onFlagGrab) onFlagGrab();
    }
}

void Player::checkEnemyCollisions(std::vector<Enemy>& enemies, std::vector<Particle>& particles) {
    if (state == PlayerState::DYING ||
        state == PlayerState::GRAB_FLAG ||
        state == PlayerState::WIN_WALK) return;

    FRect b = getBounds();

    for (auto& e : enemies) {
        if (!e.isActive() || e.isDead()) continue;
        if (e.state == EnemyState::STOMPED) continue;

        FRect eb = e.getBounds();
        if (!b.overlaps(eb)) continue;

        // Determine if stomp (Mario falling onto top of enemy)
        bool stomp = vel.y > 0.f &&
                     b.bottom() <= eb.top() + 10.f &&
                     b.bottom() >= eb.top() - 10.f;

        if (stomp) {
            e.stomp();
            vel.y = -280.f;   // bounce up
            if (onScore) onScore(SCORE_GOOMBA_STOMP);
            particles.push_back(makeScorePopup(eb.cx(), eb.top(), SCORE_GOOMBA_STOMP));
        } else {
            // Touching enemy from side or below
            if (starActive) {
                e.state      = EnemyState::DYING;
                e.vel.y      = -300.f;
                e.vel.x      = (e.pos.x < b.cx()) ? -100.f : 100.f;
                if (onScore) onScore(100);
            } else {
                hit();
            }
        }
    }
}

void Player::checkItemCollisions(std::vector<Item>& items) {
    FRect b = getBounds();
    for (auto& it : items) {
        if (it.state == ItemState::COLLECTED ||
            it.state == ItemState::SPAWNING   ||
            it.type  == ItemType::COIN_POP) continue;

        if (!b.overlaps(it.getBounds())) continue;

        it.collect();
        switch (it.type) {
        case ItemType::MUSHROOM:
            applyMushroom();
            if (onScore) onScore(SCORE_MUSHROOM);
            break;
        case ItemType::FIRE_FLOWER:
            applyFireFlower();
            if (onScore) onScore(SCORE_MUSHROOM);
            break;
        case ItemType::STAR:
            applyStar();
            if (onScore) onScore(SCORE_STAR);
            break;
        default: break;
        }
    }
}

// ── Power-ups ─────────────────────────────────────────────────────────────────
void Player::applyMushroom() {
    if (size == MarioSize::SMALL) {
        size   = MarioSize::SUPER;
        pos.y -= MARIO_SUPER_H - MARIO_SMALL_H;
        state  = PlayerState::GROWING;
        stateTimer = 0.f;
    }
}
void Player::applyFireFlower() {
    if (size == MarioSize::SMALL) {
        size   = MarioSize::FIRE;
        pos.y -= MARIO_SUPER_H - MARIO_SMALL_H;
    } else {
        size = MarioSize::FIRE;
    }
}
void Player::applyStar() {
    starActive = true;
    m_starTimer = 10.f;
    m_invTimer  = 10.f;
}

void Player::hit() {
    if (m_invTimer > 0.f || starActive) return;   // still invincible
    if (state == PlayerState::DYING) return;

    if (size != MarioSize::SMALL) {
        size       = MarioSize::SMALL;
        pos.y     += MARIO_SUPER_H - MARIO_SMALL_H;
        state      = PlayerState::SHRINKING;
        stateTimer = 0.f;
        m_invTimer = INVINCIBLE_TIME;
    } else {
        // Small Mario dies
        state      = PlayerState::DYING;
        stateTimer = 0.f;
        vel.x      = 0.f;
        vel.y      = -500.f;
        isDead     = true;
        if (onDeath) onDeath();
    }
}

// ── Main update ───────────────────────────────────────────────────────────────
void Player::update(float dt, Tilemap& map,
                    std::vector<Enemy>& enemies,
                    std::vector<Item>&  items,
                    std::vector<Particle>& particles) {
    animTimer  += dt;
    stateTimer += dt;

    if (m_invTimer  > 0.f) m_invTimer  -= dt;
    if (m_starTimer > 0.f) { m_starTimer -= dt; if (m_starTimer <= 0.f) starActive = false; }

    // ── Death spin ────────────────────────────────────────────────────────────
    if (state == PlayerState::DYING) {
        if (stateTimer < 0.3f) return;   // brief pause before launch
        vel.y += GRAVITY * dt;
        pos.y += vel.y * dt;
        return;
    }

    // ── Growing/shrinking animation ───────────────────────────────────────────
    if (state == PlayerState::GROWING || state == PlayerState::SHRINKING) {
        if (stateTimer > 0.7f) {
            state      = PlayerState::IDLE;
            stateTimer = 0.f;
        }
        return;   // no input during transition
    }

    // ── Flag slide ────────────────────────────────────────────────────────────
    if (state == PlayerState::GRAB_FLAG) {
        float poleBot = (float)(FLAGPOLE_BOT_ROW + 1) * TILE_SIZE - hitboxH();
        if (pos.y < poleBot) {
            pos.y += FLAG_SLIDE_SPEED * dt;
        } else {
            pos.y = poleBot;
            state  = PlayerState::WIN_WALK;
            stateTimer = 0.f;
            vel.x  = 100.f;
            pos.x += (float)TILE_SIZE;  // step to right side of pole
        }
        return;
    }

    // ── Win walk ──────────────────────────────────────────────────────────────
    if (state == PlayerState::WIN_WALK) {
        facingRight = true;
        pos.x += 100.f * dt;
        if (stateTimer > WIN_WALK_DURATION) {
            isWin = true;
        }
        return;
    }

    // ── Camera left-edge clamp ────────────────────────────────────────────────
    // (handled in Game::update)

    // ── Horizontal movement ───────────────────────────────────────────────────
    float maxSpeed = m_run ? RUN_SPEED : WALK_SPEED;
    float accel    = m_run ? RUN_ACCEL : WALK_ACCEL;

    if (m_left && !m_right) {
        vel.x       -= accel * dt;
        facingRight  = false;
    } else if (m_right && !m_left) {
        vel.x       += accel * dt;
        facingRight  = true;
    } else {
        // Friction
        if (vel.x > 0.f) vel.x = std::max(0.f, vel.x - FRICTION * dt);
        else              vel.x = std::min(0.f, vel.x + FRICTION * dt);
    }
    vel.x = clampf(vel.x, -maxSpeed, maxSpeed);

    // ── Vertical movement / jumping ───────────────────────────────────────────
    if (m_jumpJustPressed && onGround) {
        vel.y          = JUMP_VEL;
        onGround       = false;
        m_jumpHeld     = true;
        m_jumpHeldTimer = 0.f;
    }

    if (m_jump && m_jumpHeld && vel.y < 0.f) {
        m_jumpHeldTimer += dt;
        if (m_jumpHeldTimer > JUMP_HOLD_TIME) {
            m_jumpHeld = false;
        }
    } else if (!m_jump) {
        m_jumpHeld = false;
    }

    // Apply gravity (lower while holding jump up)
    float grav = (m_jumpHeld && vel.y < 0.f) ? GRAVITY * 0.35f : GRAVITY;
    if (vel.y > 0.f && !onGround) grav = LOW_JUMP_GRAV;   // fall faster when not rising
    vel.y += grav * dt;
    if (vel.y > MAX_FALL_SPEED) vel.y = MAX_FALL_SPEED;

    // ── Integrate position ────────────────────────────────────────────────────
    pos.x += vel.x * dt;
    resolveCollisionX(map);

    pos.y += vel.y * dt;
    resolveCollisionY(map, particles);

    // ── Clamp to level bounds ──────────────────────────────────────────────────
    if (pos.x < 0.f) { pos.x = 0.f; vel.x = 0.f; }
    if (pos.x > (float)(LEVEL_PIXEL_W - TILE_SIZE)) pos.x = (float)(LEVEL_PIXEL_W - TILE_SIZE);

    // ── Kill if fell into pit ─────────────────────────────────────────────────
    if (pos.y > LEVEL_PIXEL_H + TILE_SIZE) {
        if (state != PlayerState::DYING) {
            state  = PlayerState::DYING;
            isDead = true;
            if (onDeath) onDeath();
        }
    }

    // ── Collectibles ──────────────────────────────────────────────────────────
    checkCoinTiles(map, particles);
    checkItemCollisions(items);
    checkEnemyCollisions(enemies, particles);
    checkFlagpole();

    // ── Animation state ───────────────────────────────────────────────────────
    if (isDead) return;   // don't overwrite DYING state set by pit/hit checks

    float spd = std::fabs(vel.x);
    if (!onGround) {
        state = PlayerState::JUMPING;
    } else if (spd > 1.f) {
        state = (spd > WALK_SPEED * 0.8f) ? PlayerState::RUNNING : PlayerState::WALKING;
    } else {
        state = PlayerState::IDLE;
    }

    if (onGround && m_prevOnGround != onGround) animTimer = 0.f;
    m_prevOnGround = onGround;
    animFrame = (int)(animTimer * 10.f) % 3;
}

void Player::draw(SDL_Renderer* r, const Camera& cam) const {
    int sx = cam.toScreenX(pos.x);
    int sy = cam.toScreenY(pos.y);

    if (state == PlayerState::DYING) {
        DrawMario(r, sx, sy, facingRight, PlayerState::IDLE, size, animTimer, false);
        return;
    }

    // Invincibility flash
    bool flash = (m_invTimer > 0.f) && ((int)(m_invTimer * 15.f) % 2 == 0);
    if (flash && !starActive) return;

    DrawMario(r, sx, sy, facingRight, state, size, animTimer, starActive);
}
