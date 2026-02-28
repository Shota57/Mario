#include "Camera.h"
#include "Constants.h"
#include <algorithm>

void Camera::reset() {
    m_x = 0.f;
}

void Camera::update(float playerX, float /*dt*/) {
    // Camera tracks Mario but only scrolls right
    float target = playerX - SCREEN_W * 0.38f;
    if (target > m_x)
        m_x = target;

    // Clamp to level bounds
    m_x = std::max(0.f, std::min(m_x, (float)(LEVEL_PIXEL_W - SCREEN_W)));
}

SDL_Rect Camera::worldToScreen(float wx, float wy, float w, float h) const {
    return SDL_Rect{
        (int)(wx - m_x),
        (int)(wy),
        (int)w,
        (int)h
    };
}
