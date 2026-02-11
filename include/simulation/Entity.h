#pragma once
#include <cstdint>

struct Entity {
    float x, y;
    float vx, vy;
    uint32_t color;
    bool active = true;
};
