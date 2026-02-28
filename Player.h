#pragma once
#include "Vec2.h"
#include "Constants.h"
#include <SDL.h>
#include <vector>
#include <functional>

class Tilemap;
class Camera;
class Enemy;
class Item;
struct Particle;

enum class MarioSize  { SMALL, SUPER, FIRE };
enum class PlayerState {
    IDLE,
    WALKING,
    RUNNING,
    JUMPING,
    FALLING,
    GROWING,        // mushroom size-up animation
    SHRINKING,      // hit-and-shrink animation
    INVINCIBLE,     // star power
    DYING,          // death spin
    GRAB_FLAG,      // touching flagpole (sliding down)
    WIN_WALK,       // walking to castle after flag
};

class Player {
public:
    // Callbacks issued by Player logic (handled in Game)
    std::function<void(int score)>       onScore;
    std::function<void()>                onCoin;
    std::function<void(float wx,float wy, int score)> onScoreParticle;
    std::function<void(float wx,float wy)>            onBrickBreak;
    std::function<void(int col,int row)>              onBlockHit;
    std::function<void()>                onDeath;
    std::function<void()>                onFlagGrab;

    void reset(bool fullReset = false);
    void setInput(bool left, bool right, bool jump, bool run, bool jumpJustPressed);
    void update(float dt, Tilemap& map,
                std::vector<Enemy>& enemies,
                std::vector<Item>&  items,
                std::vector<Particle>& particles);
    void draw(SDL_Renderer* r, const Camera& cam) const;

    // Power-up / damage
    void applyMushroom();
    void applyFireFlower();
    void applyStar();
    void hit();         // called when touching an enemy (not stomp)

    FRect getBounds() const;

    Vec2        pos;          // top-left of hitbox in world space
    Vec2        vel;
    MarioSize   size      = MarioSize::SMALL;
    PlayerState state     = PlayerState::IDLE;
    bool        facingRight = true;
    bool        onGround    = false;
    float       animTimer   = 0.f;
    int         animFrame   = 0;
    float       stateTimer  = 0.f;
    bool        isDead      = false;
    bool        isWin       = false;
    bool        starActive  = false;

private:
    bool  m_left = false, m_right = false, m_jump = false, m_run = false;
    bool  m_jumpJustPressed = false;
    bool  m_prevOnGround    = false;
    float m_jumpHeldTimer   = 0.f;
    bool  m_jumpHeld        = false;
    float m_invTimer        = 0.f;
    float m_starTimer       = 0.f;
    int   m_flashCounter    = 0;

    void resolveCollisionX(Tilemap& map);
    void resolveCollisionY(Tilemap& map, std::vector<Particle>& particles);
    void checkEnemyCollisions(std::vector<Enemy>& enemies, std::vector<Particle>& particles);
    void checkItemCollisions(std::vector<Item>& items);
    void checkCoinTiles(Tilemap& map, std::vector<Particle>& particles);
    void checkFlagpole();

    float hitboxW() const;
    float hitboxH() const;
};
