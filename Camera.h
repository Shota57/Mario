#pragma once
#include "Constants.h"
#include <SDL.h>

class Camera {
public:
    void reset();
    void update(float playerX, float dt);

    float x() const { return m_x; }
    float y() const { return 0.f; }  // vertical scrolling unused in 1-1

    // Convert world coordinates to screen coordinates
    int   toScreenX(float worldX) const { return static_cast<int>(worldX - m_x); }
    int   toScreenY(float worldY) const { return static_cast<int>(worldY); }

    SDL_Rect worldToScreen(float wx, float wy, float w, float h) const;

    // Keep entity from going left of camera edge
    float leftEdge() const { return m_x; }

private:
    float m_x = 0.f;
};
