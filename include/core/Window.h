#pragma once
#include <string>
#include <SDL2/SDL.h>

class Window {
public:
    Window(const std::string& title, int width, int height);
    ~Window();

    void Clear();
    void Present();

    SDL_Window* GetNativeWindow() const { return m_Window; }
    SDL_Renderer* GetRenderer() const { return m_Renderer; }

private:
    SDL_Window* m_Window = nullptr;
    SDL_Renderer* m_Renderer = nullptr;
    int m_Width;
    int m_Height;
};
