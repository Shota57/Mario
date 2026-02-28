#include "Game.h"
#include "Sprites.h"
#include "LevelData.h"
#include "Constants.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>

// ── Init / Shutdown ───────────────────────────────────────────────────────────
bool Game::init() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;

    m_window = SDL_CreateWindow(
        "Super Mario Bros - World 1-1",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN);
    if (!m_window) return false;

    m_renderer = SDL_CreateRenderer(m_window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!m_renderer) return false;

    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);

    InitLevelData();   // build World 1-1 tile grid + enemy spawns

    return true;
}

Game::~Game() {
    if (m_renderer) SDL_DestroyRenderer(m_renderer);
    if (m_window)   SDL_DestroyWindow(m_window);
    SDL_Quit();
}

// ── Main loop ──────────────────────────────────────────────────────────────────
void Game::run() {
    const float FIXED_DT  = 1.f / TARGET_FPS;
    Uint64      prevTicks = SDL_GetTicks64();

    while (true) {
        // ── Events ────────────────────────────────────────────────────────────
        SDL_Event evt;
        while (SDL_PollEvent(&evt)) {
            if (evt.type == SDL_QUIT) return;
        }

        // ── Input ─────────────────────────────────────────────────────────────
        memcpy(m_prevKeys, m_keys, sizeof(m_keys));
        const Uint8* kb = SDL_GetKeyboardState(nullptr);
        for (int i = 0; i < SDL_NUM_SCANCODES; i++)
            m_keys[i] = kb[i] != 0;

        // ── Fixed-step timing ──────────────────────────────────────────────────
        Uint64 now = SDL_GetTicks64();
        float elapsed = (now - prevTicks) / 1000.f;
        prevTicks = now;
        if (elapsed > 0.05f) elapsed = 0.05f;  // clamp spike

        // ── Update ────────────────────────────────────────────────────────────
        switch (m_state) {
        case GameState::TITLE:       updateTitle(elapsed);      break;
        case GameState::PLAYING:     updatePlaying(elapsed);    break;
        case GameState::PLAYER_DYING:updateDying(elapsed);      break;
        case GameState::GAME_OVER:   updateGameOver(elapsed);   break;
        case GameState::LEVEL_CLEAR: updateLevelClear(elapsed); break;
        case GameState::WIN:         updateWin(elapsed);        break;
        }

        // ── Render ────────────────────────────────────────────────────────────
        SDL_SetRenderDrawColor(m_renderer, 100, 148, 255, 255);
        SDL_RenderClear(m_renderer);

        switch (m_state) {
        case GameState::TITLE:
        case GameState::WIN:
            renderTitle();
            break;
        case GameState::PLAYING:
        case GameState::PLAYER_DYING:
        case GameState::LEVEL_CLEAR:
            renderPlaying();
            break;
        case GameState::GAME_OVER:
            renderPlaying();
            renderGameOver();
            break;
        }

        SDL_RenderPresent(m_renderer);
    }
}

// ── Level setup ───────────────────────────────────────────────────────────────
void Game::initLevel() {
    // Re-init level data (restores broken bricks, used ? blocks, etc.)
    InitLevelData();
    m_tilemap.load();
    m_camera.reset();

    m_player.reset(false);
    // Wire up callbacks
    m_player.onScore = [this](int s) {
        m_hud.addScore(s);
    };
    m_player.onCoin = [this]() {
        m_hud.addCoin();
    };
    m_player.onScoreParticle = [this](float wx, float wy, int s) {
        spawnScorePopup(wx, wy, s);
    };
    m_player.onBrickBreak = [this](float wx, float wy) {
        spawnBrickDebris(wx, wy);
    };
    m_player.onBlockHit = [this](int c, int r) {
        handleBlockHit(c, r);
    };
    m_player.onDeath = [this]() {
        m_state      = GameState::PLAYER_DYING;
        m_stateTimer = 0.f;
    };
    m_player.onFlagGrab = [this]() {
        // Score based on grab height
        float grabY    = m_player.pos.y;
        float poleTopY = (float)(FLAGPOLE_TOP_ROW * TILE_SIZE);
        float poleBotY = (float)(FLAGPOLE_BOT_ROW * TILE_SIZE);
        float frac     = 1.f - (grabY - poleTopY) / (poleBotY - poleTopY);
        frac = std::max(0.f, std::min(1.f, frac));
        if      (frac > 0.9f) m_flagScore = SCORE_FLAG_5000;
        else if (frac > 0.7f) m_flagScore = SCORE_FLAG_2000;
        else if (frac > 0.4f) m_flagScore = SCORE_FLAG_800;
        else if (frac > 0.2f) m_flagScore = SCORE_FLAG_500;
        else                  m_flagScore = SCORE_FLAG_200;
        m_hud.addScore(m_flagScore);
    };

    // Spawn enemies
    m_enemies.clear();
    for (auto& sp : g_EnemySpawns) {
        Enemy e;
        // Koopa is taller – adjust Y so feet align with ground
        float ey = sp.y - ((sp.type == EnemySpawn::Type::KOOPA_GREEN)
                           ? (38.f - MARIO_SMALL_H) : 0.f);
        e.init(sp.type == EnemySpawn::Type::GOOMBA
               ? EnemyType::GOOMBA : EnemyType::KOOPA_GREEN,
               sp.x, ey);
        m_enemies.push_back(e);
    }

    m_items.clear();
    m_particles.clear();

    m_hud.resetTime();
    m_stateTimer    = 0.f;
    m_winWalkTimer  = 0.f;
}

// ── Input helpers ─────────────────────────────────────────────────────────────
bool Game::keyJustPressed(SDL_Scancode sc) const {
    return m_keys[sc] && !m_prevKeys[sc];
}
bool Game::keyHeld(SDL_Scancode sc) const {
    return m_keys[sc];
}

void Game::processInput() {
    bool left  = keyHeld(SDL_SCANCODE_LEFT)  || keyHeld(SDL_SCANCODE_A);
    bool right = keyHeld(SDL_SCANCODE_RIGHT) || keyHeld(SDL_SCANCODE_D);
    bool jump  = keyHeld(SDL_SCANCODE_SPACE) || keyHeld(SDL_SCANCODE_Z)
              || keyHeld(SDL_SCANCODE_UP)    || keyHeld(SDL_SCANCODE_W);
    bool run   = keyHeld(SDL_SCANCODE_X)     || keyHeld(SDL_SCANCODE_LSHIFT);
    bool jjp   = keyJustPressed(SDL_SCANCODE_SPACE)
              || keyJustPressed(SDL_SCANCODE_Z)
              || keyJustPressed(SDL_SCANCODE_UP)
              || keyJustPressed(SDL_SCANCODE_W);
    m_player.setInput(left, right, jump, run, jjp);
}

// ── Block hit logic ───────────────────────────────────────────────────────────
void Game::handleBlockHit(int col, int row) {
    TileType t = m_tilemap.getTile(col, row);
    if (t == TileType::EMPTY) return;

    m_tilemap.triggerBlockBump(col, row);

    float wx = (float)col * TILE_SIZE;
    float wy = (float)row * TILE_SIZE;

    if (isQuestionBlock(t)) {
        spawnItemFromBlock(t, col, row);
        m_tilemap.setTile(col, row, TileType::QUESTION_USED);

    } else if (isBrick(t)) {
        if (m_player.size != MarioSize::SMALL) {
            // Super/Fire Mario breaks bricks
            m_tilemap.setTile(col, row, TileType::EMPTY);
            spawnBrickDebris(wx, wy);
            m_hud.addScore(50);
        }
        // Small Mario just bumps (animation already triggered)
    }

    // Stomp any enemy sitting on top of this block
    for (auto& e : m_enemies) {
        if (!e.isActive() || e.isDead()) continue;
        FRect eb = e.getBounds();
        float blockTopY = (float)row * TILE_SIZE;
        if (eb.bottom() >= blockTopY - 4.f && eb.bottom() <= blockTopY + 4.f) {
            float blockCX = wx + TILE_SIZE * 0.5f;
            if (eb.cx() > wx && eb.cx() < wx + TILE_SIZE) {
                e.stomp();
                m_hud.addScore(SCORE_GOOMBA_STOMP);
                spawnScorePopup(eb.cx(), eb.top(), SCORE_GOOMBA_STOMP);
            }
        }
    }
}

void Game::spawnItemFromBlock(TileType blockType, int col, int row) {
    float wx = (float)col * TILE_SIZE + (TILE_SIZE - 28.f) * 0.5f;
    float wy = (float)(row - 1) * TILE_SIZE;   // spawn just above block

    if (blockType == TileType::QUESTION_MUSHROOM) {
        ItemType it = (m_player.size == MarioSize::SMALL)
                     ? ItemType::MUSHROOM : ItemType::FIRE_FLOWER;
        Item item;
        item.init(it, wx, (float)row * TILE_SIZE);
        m_items.push_back(item);
    } else if (blockType == TileType::QUESTION_STAR) {
        Item item;
        item.init(ItemType::STAR, wx, (float)row * TILE_SIZE);
        m_items.push_back(item);
    } else {
        // QUESTION_COIN → coin pop + score
        Item coin;
        coin.init(ItemType::COIN_POP, wx, (float)row * TILE_SIZE);
        m_items.push_back(coin);
        m_hud.addScore(SCORE_BLOCK_COIN);
        m_hud.addCoin();
        spawnScorePopup((float)col * TILE_SIZE + TILE_SIZE * 0.5f,
                        (float)row * TILE_SIZE, SCORE_BLOCK_COIN);
    }
}

void Game::spawnBrickDebris(float wx, float wy) {
    auto pieces = makeBrickDebris(wx, wy);
    m_particles.insert(m_particles.end(), pieces.begin(), pieces.end());
}

void Game::spawnScorePopup(float wx, float wy, int score) {
    m_particles.push_back(makeScorePopup(wx, wy, score));
}

// ── Update functions ──────────────────────────────────────────────────────────
void Game::updateTitle(float dt) {
    m_stateTimer += dt;
    if (keyJustPressed(SDL_SCANCODE_RETURN) || keyJustPressed(SDL_SCANCODE_SPACE)) {
        m_hud = HUD{};
        m_hud.lives = INITIAL_LIVES;
        initLevel();
        m_state = GameState::PLAYING;
    }
}

void Game::updatePlaying(float dt) {
    if (m_hud.timeExpired()) {
        m_player.hit();   // time-up = death
    }

    processInput();
    m_hud.update(dt);
    m_tilemap.update(dt);

    m_player.update(dt, m_tilemap, m_enemies, m_items, m_particles);

    // Camera left-edge clamp
    float camLeft = m_camera.leftEdge();
    if (m_player.pos.x < camLeft) {
        m_player.pos.x = camLeft;
        m_player.vel.x = std::max(0.f, m_player.vel.x);
    }

    m_camera.update(m_player.pos.x, dt);

    // Update enemies
    for (auto& e : m_enemies) {
        e.checkActivation(m_camera.x());
        e.update(dt, m_tilemap);
    }
    m_enemies.erase(
        std::remove_if(m_enemies.begin(), m_enemies.end(),
                       [](const Enemy& e) { return e.isDead(); }),
        m_enemies.end());

    // Update items
    for (auto& it : m_items) it.update(dt, m_tilemap);
    m_items.erase(
        std::remove_if(m_items.begin(), m_items.end(),
                       [](const Item& it) { return it.isDone(); }),
        m_items.end());

    // Update particles
    for (auto& p : m_particles) p.update(dt);
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
                       [](const Particle& p) { return p.isDead(); }),
        m_particles.end());

    // Level clear transition
    if (m_player.isWin) {
        m_state      = GameState::LEVEL_CLEAR;
        m_stateTimer = 0.f;
    }
}

void Game::updateDying(float dt) {
    m_stateTimer += dt;
    // Keep ticking player so death physics (gravity) runs via Player::update
    m_player.update(dt, m_tilemap, m_enemies, m_items, m_particles);

    if (m_stateTimer > DEATH_ANIM_TIME) {
        m_hud.loseLife();
        if (m_hud.lives <= 0) {
            m_state      = GameState::GAME_OVER;
            m_stateTimer = 0.f;
        } else {
            initLevel();
            m_state = GameState::PLAYING;
        }
    }
}

void Game::updateGameOver(float dt) {
    m_stateTimer += dt;
    if (m_stateTimer > 4.f ||
        keyJustPressed(SDL_SCANCODE_RETURN) || keyJustPressed(SDL_SCANCODE_SPACE)) {
        m_state      = GameState::TITLE;
        m_stateTimer = 0.f;
    }
}

void Game::updateLevelClear(float dt) {
    m_stateTimer += dt;

    // Tick the player so flag-slide and win-walk animations actually run
    m_player.update(dt, m_tilemap, m_enemies, m_items, m_particles);
    m_camera.update(m_player.pos.x, dt);

    for (auto& p : m_particles) p.update(dt);
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
                       [](const Particle& p) { return p.isDead(); }),
        m_particles.end());

    // Transition to WIN after the whole flag/walk sequence completes
    if (m_stateTimer > 6.f) {
        m_state      = GameState::WIN;
        m_stateTimer = 0.f;
    }
}

void Game::updateWin(float dt) {
    m_stateTimer += dt;
    if (m_stateTimer > 5.f ||
        keyJustPressed(SDL_SCANCODE_RETURN) || keyJustPressed(SDL_SCANCODE_SPACE)) {
        m_state      = GameState::TITLE;
        m_stateTimer = 0.f;
    }
}

// ── Render functions ───────────────────────────────────────────────────────────
void Game::renderLevelScene() {
    float camX = m_camera.x();

    // ── Background ─────────────────────────────────────────────────────────────
    DrawBackground(m_renderer, camX);

    // ── Tiles ──────────────────────────────────────────────────────────────────
    int startCol = (int)(camX / TILE_SIZE) - 1;
    int endCol   = startCol + (SCREEN_W / TILE_SIZE) + 3;
    if (startCol < 0) startCol = 0;
    if (endCol > LEVEL_COLS) endCol = LEVEL_COLS;

    for (int r = 0; r < LEVEL_ROWS; r++) {
        for (int c = startCol; c < endCol; c++) {
            TileType t = m_tilemap.getTile(c, r);
            if (t == TileType::EMPTY) continue;

            int  sx      = m_camera.toScreenX((float)c * TILE_SIZE);
            int  sy      = r * TILE_SIZE;
            float bumpOff = 0.f;

            // Check if this tile has an active bump animation
            for (auto& ba : m_tilemap.getAnimatedBlocks()) {
                if (ba.col == c && ba.row == r) {
                    bumpOff = ba.offsetY;
                    break;
                }
            }
            DrawTile(m_renderer, t, sx, sy, TILE_SIZE, bumpOff);
        }
    }

    // ── Flagpole ───────────────────────────────────────────────────────────────
    {
        int fsx    = m_camera.toScreenX((float)FLAGPOLE_COL * TILE_SIZE);
        int topSY  = FLAGPOLE_TOP_ROW  * TILE_SIZE;
        int botSY  = (FLAGPOLE_BOT_ROW + 1) * TILE_SIZE;
        DrawFlagPole(m_renderer, fsx, topSY, botSY);

        // Flag position (slides down during level clear)
        float flagY = (m_state == GameState::LEVEL_CLEAR || m_state == GameState::WIN)
                     ? std::min((float)(FLAGPOLE_BOT_ROW - 1) * TILE_SIZE,
                                (float)(FLAGPOLE_TOP_ROW * TILE_SIZE) + m_stateTimer * 120.f)
                     : (float)(FLAGPOLE_TOP_ROW * TILE_SIZE);
        DrawFlag(m_renderer, fsx, (int)flagY);
    }

    // ── Items ──────────────────────────────────────────────────────────────────
    for (auto& it : m_items)    it.draw(m_renderer, m_camera);

    // ── Enemies ────────────────────────────────────────────────────────────────
    for (auto& e  : m_enemies)  e.draw(m_renderer, m_camera);

    // ── Player ─────────────────────────────────────────────────────────────────
    m_player.draw(m_renderer, m_camera);

    // ── Particles ──────────────────────────────────────────────────────────────
    for (auto& p  : m_particles) p.draw(m_renderer, m_camera);

    // ── Score number particles (draw text) ────────────────────────────────────
    for (auto& p : m_particles) {
        if (p.type == ParticleType::SCORE_NUMBER && p.scoreValue > 0) {
            int sx = m_camera.toScreenX(p.pos.x);
            int sy = m_camera.toScreenY(p.pos.y);
            Uint8 alpha = (Uint8)(255.f * std::max(0.f, p.life / p.maxLife));
            SDL_Color col = {255, 255, 255, alpha};
            DrawInt(m_renderer, p.scoreValue, sx, sy, 2, col);
        }
    }
}

void Game::renderPlaying() {
    renderLevelScene();
    m_hud.draw(m_renderer);
}

void Game::renderTitle() {
    SDL_SetRenderDrawColor(m_renderer, 100, 148, 255, 255);
    SDL_RenderClear(m_renderer);

    DrawBackground(m_renderer, 0.f);

    // Title box
    SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 180);
    SDL_Rect box = {80, 80, SCREEN_W - 160, SCREEN_H - 160};
    SDL_RenderFillRect(m_renderer, &box);

    SDL_Color white  = Pal::WHITE;
    SDL_Color yellow = Pal::COIN_YELLOW;
    SDL_Color red    = {255, 100, 100, 255};

    if (m_state == GameState::TITLE) {
        DrawString(m_renderer, "SUPER MARIO BROS",  120, 120, 3, yellow);
        DrawString(m_renderer, "WORLD 1-1",         260, 200, 3, white);
        DrawString(m_renderer, "CONTROLS",          140, 270, 2, white);
        DrawString(m_renderer, "ARROW KEYS - MOVE", 140, 294, 2, white);
        DrawString(m_renderer, "SPACE - JUMP",      140, 314, 2, white);
        DrawString(m_renderer, "LSHIFT - RUN",      140, 334, 2, white);

        bool blink = ((int)(m_stateTimer * 3.f) % 2 == 0);
        if (blink)
            DrawString(m_renderer, "PRESS ENTER TO START", 148, 380, 2, yellow);
    } else {
        // WIN screen
        DrawString(m_renderer, "CONGRATULATIONS", 130, 150, 3, yellow);
        DrawString(m_renderer, "YOU BEAT 1-1",    200, 220, 3, white);
        char scoreBuf[32];
        snprintf(scoreBuf, sizeof(scoreBuf), "SCORE  %07d", m_hud.score);
        DrawString(m_renderer, scoreBuf,          160, 300, 2, white);
        DrawString(m_renderer, "PRESS ENTER",     220, 360, 2, yellow);
    }

}

void Game::renderGameOver() {
    SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 200);
    SDL_Rect overlay = {0, 0, SCREEN_W, SCREEN_H};
    SDL_RenderFillRect(m_renderer, &overlay);

    SDL_Color red = {255, 80, 80, 255};
    DrawString(m_renderer, "GAME OVER", 240, 200, 4, red);
    DrawString(m_renderer, "PRESS ENTER", 230, 290, 2, Pal::WHITE);
}

void Game::renderWin() {
    renderTitle();
}
