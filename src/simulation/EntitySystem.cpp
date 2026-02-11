#include "simulation/EntitySystem.h"
#include "simulation/WorldGrid.h"
#include <SDL2/SDL.h>
#include <omp.h>
#include <cstdlib> // rand

void EntitySystem::Init(int count) {
    m_Entities.resize(count);
    for (auto& e : m_Entities) {
        // Random usage, for now just simple rand()
        e.x = static_cast<float>(rand() % 320); // Grid width
        e.y = static_cast<float>(rand() % 100); 
        e.vx = (rand() % 100 - 50) / 10.0f;
        e.vy = (rand() % 100 - 50) / 10.0f;
        e.color = 0xFF0000FF + (rand() % 0xFF) * 256; // Randomish red/orange
        e.active = true;
    }
}

void EntitySystem::Update(float dt, WorldGrid* grid) {
    // Parallelize this loop using OpenMP
    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < m_Entities.size(); ++i) {
        Entity& e = m_Entities[i];
        if (!e.active) continue;

        // Basic kinematics
        e.x += e.vx * dt;
        e.y += e.vy * dt;

        // Gravity
        e.vy += 9.8f * dt;

        // Bounds checking (bounce)
        if (e.x < 0) { e.x = 0; e.vx = -e.vx; }
        if (e.x >= grid->GetWidth()) { e.x = grid->GetWidth() - 1; e.vx = -e.vx; }
        // Floor collision
        if (e.y >= grid->GetHeight()) { 
            e.y = grid->GetHeight() - 1; 
            e.vy = -e.vy * 0.8f; // Damping
        }
        else if (e.y < 0) { e.y = 0; e.vy = -e.vy; }

        // Grid interaction (simple)
        int gx = static_cast<int>(e.x);
        int gy = static_cast<int>(e.y);
        /* 
        // Example: Entity burns sand?
        if (grid->Get(gx, gy) != 0) {
             // Collision with sand
        }
        */
    }
}

void EntitySystem::Render(SDL_Renderer* renderer, int screenWidth, int screenHeight) {
    // Rendering is serial (SDL limitation)
    // Map grid coords to screen coords
    float scaleX = static_cast<float>(screenWidth) / 320.0f; // Hardcoded grid size for now
    float scaleY = static_cast<float>(screenHeight) / 180.0f;

    SDL_SetRenderDrawColor(renderer, 255, 50, 50, 255);
    
    // Draw points
    // Optimization: Use SDL_RenderDrawPoints with an array
    std::vector<SDL_Point> points;
    points.reserve(m_Entities.size());

    for (const auto& e : m_Entities) {
        if (!e.active) continue;
        SDL_Point p;
        p.x = static_cast<int>(e.x * scaleX);
        p.y = static_cast<int>(e.y * scaleY);
        points.push_back(p);
    }

    SDL_RenderDrawPoints(renderer, points.data(), points.size());
}
