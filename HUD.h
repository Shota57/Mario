#pragma once
#include <SDL.h>
#include <string>

class HUD {
public:
    int   score = 0;
    int   coins = 0;
    int   lives = 3;
    float timeLeft = 400.f;
    bool  timeWarning = false;

    void update(float dt);
    void draw(SDL_Renderer* r) const;

    void addScore(int v)  { score += v; }
    void addCoin()        { coins = (coins + 1) % 100; if (coins == 0) lives++; }
    void loseLife()       { lives--; }
    void resetTime()      { timeLeft = 400.f; timeWarning = false; }
    bool timeExpired()    const { return timeLeft <= 0.f; }
    int  getTimeInt()     const { return (int)timeLeft; }

private:
    float m_flashTimer = 0.f;
};
