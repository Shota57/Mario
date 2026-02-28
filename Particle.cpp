#include "Particle.h"
#include "Camera.h"
#include "Constants.h"
#include <SDL.h>
#include <cmath>

void Particle::update(float dt) {
    vel.y += 800.f * dt;   // gravity on debris
    pos   += vel * dt;
    life  -= dt;
}

void Particle::draw(SDL_Renderer* r, const Camera& cam) const {
    // SCORE_NUMBER particles are rendered as text by Game::renderLevelScene
    if (type == ParticleType::SCORE_NUMBER) return;

    int sx = cam.toScreenX(pos.x);
    int sy = cam.toScreenY(pos.y);
    if (sx < -size || sx > SCREEN_W + size) return;

    // Fade out
    Uint8 alpha = (Uint8)(255.f * std::max(0.f, life / maxLife));

    SDL_SetRenderDrawColor(r, color.r, color.g, color.b, alpha);
    SDL_Rect rect = {sx - size/2, sy - size/2, size, size};
    SDL_RenderFillRect(r, &rect);
}

// ── Factories ─────────────────────────────────────────────────────────────────

std::vector<Particle> makeBrickDebris(float wx, float wy) {
    // Four chunks fly outward
    static const Vec2 dirs[4] = {{-60.f,-380.f},{60.f,-380.f},{-30.f,-280.f},{30.f,-280.f}};
    SDL_Color col = {200, 76, 12, 255};
    std::vector<Particle> out;
    for (auto& d : dirs) {
        Particle p;
        p.pos      = {wx + 14.f, wy + 14.f};
        p.vel      = d;
        p.type     = ParticleType::BRICK_DEBRIS;
        p.life     = 0.65f;
        p.maxLife  = 0.65f;
        p.color    = col;
        p.size     = 8;
        out.push_back(p);
    }
    return out;
}

Particle makeScorePopup(float wx, float wy, int score) {
    Particle p;
    p.pos       = {wx, wy - 8.f};
    p.vel       = {0.f, -60.f};
    p.type      = ParticleType::SCORE_NUMBER;
    p.life      = 0.8f;
    p.maxLife   = 0.8f;
    p.color     = {252, 252, 252, 255};
    p.size      = 6;
    p.scoreValue = score;
    return p;
}

Particle makeCoinRise(float wx, float wy) {
    Particle p;
    p.pos      = {wx + 6.f, wy};
    p.vel      = {0.f, -260.f};
    p.type     = ParticleType::COIN_RISE;
    p.life     = 0.5f;
    p.maxLife  = 0.5f;
    p.color    = {252, 200, 0, 255};
    p.size     = 10;
    return p;
}
