#pragma once
#include "Vec2.h"
#include <SDL.h>
#include <vector>

class Camera;

enum class ParticleType {
    BRICK_DEBRIS,
    SCORE_NUMBER,
    COIN_RISE,
};

struct Particle {
    Vec2        pos;
    Vec2        vel;
    ParticleType type;
    float       life;
    float       maxLife;
    SDL_Color   color;
    int         size = 4;
    int         scoreValue = 0;   // used by SCORE_NUMBER type

    void update(float dt);
    void draw(SDL_Renderer* r, const Camera& cam) const;
    bool isDead() const { return life <= 0.f; }
};

// Factory helpers
std::vector<Particle> makeBrickDebris(float wx, float wy);
Particle              makeScorePopup(float wx, float wy, int score);
Particle              makeCoinRise(float wx, float wy);
