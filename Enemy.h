#pragma once
#include "Vec2.h"
#include "Constants.h"
#include <SDL.h>

class Tilemap;
class Camera;

enum class EnemyType  { GOOMBA, KOOPA_GREEN };
enum class EnemyState {
    WALKING,
    STOMPED,       // squished (Goomba) or shell still (Koopa)
    SHELL_IDLE,    // Koopa shell sitting still
    SHELL_MOVING,  // Koopa shell sliding
    DYING,         // kicked / hit, flying off-screen
    DEAD
};

class Enemy {
public:
    void init(EnemyType type, float spawnX, float spawnY);
    void update(float dt, Tilemap& map);
    void draw(SDL_Renderer* r, const Camera& cam) const;

    // Called when Mario stomps from above
    void stomp();
    // Called when shell is kicked (fromLeft = Mario was to the left)
    void kickShell(bool fromLeft);

    FRect getBounds() const;
    bool  isDead()    const { return state == EnemyState::DEAD; }
    bool  isActive()  const { return m_active; }
    bool  isShell()   const { return state == EnemyState::SHELL_IDLE ||
                                      state == EnemyState::SHELL_MOVING; }

    // Activate when camera is close enough
    void checkActivation(float cameraX);

    Vec2       pos;    // top-left of entity in world coords
    EnemyType  type;
    EnemyState state  = EnemyState::WALKING;
    Vec2       vel;
    float      animTimer = 0.f;
    bool       facingRight = false;
    bool       onGround    = false;

private:
    bool  m_active     = false;
    float m_spawnX     = 0.f;
    float m_stateTimer = 0.f;

    void resolveCollisionX(Tilemap& map);
    void resolveCollisionY(Tilemap& map);
};
