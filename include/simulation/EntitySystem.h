#pragma once
#include "simulation/Entity.h"
#include <vector>

class WorldGrid;

class EntitySystem {
public:
    EntitySystem() = default;
    ~EntitySystem() = default;

    void Init(int count);
    void Update(float dt, WorldGrid* grid);
    void Render(class SDL_Renderer* renderer, int screenWidth, int screenHeight);

    size_t GetCount() const { return m_Entities.size(); }

private:
    std::vector<Entity> m_Entities;
};
