#pragma once
#include <memory>
#include <vector>

class Window;

class Engine {
public:
    static Engine& GetInstance() {
        static Engine instance;
        return instance;
    }

    void Init();
    void Run();
    void Quit();

    bool IsRunning() const { return m_IsRunning; }

private:
    Engine();
    ~Engine();
    
    // Delete copy/move
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    void HandleEvents();
    void Update();
    void Render();

    bool m_IsRunning = false;
    std::unique_ptr<Window> m_Window;

    // Simulation
    std::unique_ptr<class WorldGrid> m_Grid;
    struct SDL_Texture* m_GridTexture = nullptr;
    std::unique_ptr<class EntitySystem> m_Entities;
};
