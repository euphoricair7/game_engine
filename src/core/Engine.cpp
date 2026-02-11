#include "core/Engine.h"
#include "core/Window.h"
#include "simulation/WorldGrid.h"
#include "simulation/EntitySystem.h"
#include <SDL2/SDL.h>
#include <iostream>
#include <cstring>
#ifdef USE_CUDA
#include "simulation/Physics.cuh"
#endif


Engine::Engine() = default;
Engine::~Engine() = default;

void Engine::Init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        throw std::runtime_error("Failed to initialize SDL: " + std::string(SDL_GetError()));
    }

    m_Window = std::make_unique<Window>("Neo-Retro Engine | 0 FPS", 1280, 720);
    
    // Initialize Simulation
    m_Grid = std::make_unique<WorldGrid>(320, 180); // Low res pixels
    m_Entities = std::make_unique<EntitySystem>();
    m_Entities->Init(10000); // 10k entities
    
    #ifdef USE_CUDA
    Physics::InitGPU(m_Grid->GetWidth(), m_Grid->GetHeight());
    #endif
    
    // Create Texture for Grid
    m_GridTexture = SDL_CreateTexture(
        m_Window->GetRenderer(),
        SDL_PIXELFORMAT_ABGR8888,
        SDL_TEXTUREACCESS_STREAMING,
        m_Grid->GetWidth(),
        m_Grid->GetHeight()
    );

    if (!m_GridTexture) {
         throw std::runtime_error("Failed to create grid texture");
    }

    m_IsRunning = true;
    
    std::cout << "Engine Initialized. Systems Online." << std::endl;
}

void Engine::Run() {
    uint32_t lastTime = SDL_GetTicks();
    while (m_IsRunning) {
        uint32_t currentTime = SDL_GetTicks();
        float dt = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

        HandleEvents();
        Update(); // Pass dt? Need to change signature or store it
        // For simplicity, just use fixed dt in Update for now or store member
        if (m_Entities) m_Entities->Update(dt, m_Grid.get());

        Render();
    }
    Quit();
}

void Engine::HandleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            m_IsRunning = false;
        }
    }

    // Input polling
    int mouseX, mouseY;
    uint32_t buttons = SDL_GetMouseState(&mouseX, &mouseY);
    
    float scaleX = 1280.0f / m_Grid->GetWidth();
    float scaleY = 720.0f / m_Grid->GetHeight();

    if (buttons & SDL_BUTTON(SDL_BUTTON_LEFT)) {
        int gridX = static_cast<int>(mouseX / scaleX);
        int gridY = static_cast<int>(mouseY / scaleY);
        // Sand
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                 m_Grid->Set(gridX + dx, gridY + dy, 0xFF00CCFF);
            }
        }
    }
    else if (buttons & SDL_BUTTON(SDL_BUTTON_RIGHT)) {
        int gridX = static_cast<int>(mouseX / scaleX);
        int gridY = static_cast<int>(mouseY / scaleY);
        // Water
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                 m_Grid->Set(gridX + dx, gridY + dy, 0xFFFF0000);
            }
        }
    }
    else if (buttons & SDL_BUTTON(SDL_BUTTON_MIDDLE)) {
        int gridX = static_cast<int>(mouseX / scaleX);
        int gridY = static_cast<int>(mouseY / scaleY);
        // Fire
        for (int dy = -2; dy <= 2; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                 m_Grid->Set(gridX + dx, gridY + dy, 0xFF0000FF);
            }
        }
    }
}

void Engine::Update() {
    // Simulation Step
    // Simulation Step
    #ifdef USE_CUDA
    if (m_Grid) {
         Physics::SimulateFrame(m_Grid->GetMutableData(), m_Grid->GetWidth(), m_Grid->GetHeight(), 0.016f);
    }
    #else
    if (m_Grid) m_Grid->Update();
    #endif
}

void Engine::Render() {
    m_Window->Clear();

    // 1. Update Texture from Grid
    void* pixels;
    int pitch;
    SDL_LockTexture(m_GridTexture, nullptr, &pixels, &pitch);
    const uint32_t* gridData = m_Grid->GetData();
    memcpy(pixels, gridData, m_Grid->GetWidth() * m_Grid->GetHeight() * sizeof(uint32_t));
    SDL_UnlockTexture(m_GridTexture);

    // 2. Render Grid
    SDL_RenderCopy(m_Window->GetRenderer(), m_GridTexture, nullptr, nullptr);

    // 3. Render Entities
    if (m_Entities) {
        m_Entities->Render(m_Window->GetRenderer(), 1280, 720);
    }

    m_Window->Present();
}

void Engine::Quit() {
    if (m_GridTexture) SDL_DestroyTexture(m_GridTexture);
    SDL_Quit();
    #ifdef USE_CUDA
    Physics::CleanupGPU();
    #endif
    std::cout << "Engine Shutdown." << std::endl;
}
