#pragma once
#include <SDL.h>
#include "Tilemap.h"
#include "Camera.h"
#include "Player.h"
#include "Enemy.h"
#include "Item.h"
#include "Particle.h"
#include "HUD.h"
#include "LevelData.h"
#include <vector>
#include <string>

enum class GameState {
    TITLE,
    PLAYING,
    PLAYER_DYING,    // death spin + delay
    GAME_OVER,
    LEVEL_CLEAR,     // flag slide + walk to castle
    WIN,             // brief celebration before title
};

class Game {
public:
    bool init();
    void run();
    ~Game();

private:
    // SDL handles
    SDL_Window*   m_window   = nullptr;
    SDL_Renderer* m_renderer = nullptr;

    // Game objects
    Tilemap              m_tilemap;
    Camera               m_camera;
    Player               m_player;
    HUD                  m_hud;
    std::vector<Enemy>   m_enemies;
    std::vector<Item>    m_items;
    std::vector<Particle> m_particles;

    // State machine
    GameState m_state      = GameState::TITLE;
    float     m_stateTimer = 0.f;

    // Input
    bool m_keys[SDL_NUM_SCANCODES]{};
    bool m_prevKeys[SDL_NUM_SCANCODES]{};

    // Level clear tracking
    float m_winWalkTimer = 0.f;
    int   m_flagScore    = 0;

    // ── Private helpers ───────────────────────────────────────────────────────
    void initLevel();
    void processInput();

    void updateTitle(float dt);
    void updatePlaying(float dt);
    void updateDying(float dt);
    void updateGameOver(float dt);
    void updateLevelClear(float dt);
    void updateWin(float dt);

    void renderTitle();
    void renderPlaying();
    void renderGameOver();
    void renderWin();
    void renderLevelScene();   // tiles + entities (shared)

    // Called from player callbacks
    void spawnItemFromBlock(TileType blockType, int col, int row);
    void handleBlockHit(int col, int row);
    void spawnBrickDebris(float wx, float wy);
    void spawnScorePopup(float wx, float wy, int score);

    bool keyJustPressed(SDL_Scancode sc) const;
    bool keyHeld(SDL_Scancode sc)        const;
};
