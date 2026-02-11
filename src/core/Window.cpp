#include "core/Window.h"
#include <stdexcept>

Window::Window(const std::string& title, int width, int height) 
    : m_Width(width), m_Height(height) {
    
    m_Window = SDL_CreateWindow(
        title.c_str(),
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height,
        SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI
    );

    if (!m_Window) {
        throw std::runtime_error("Failed to create window: " + std::string(SDL_GetError()));
    }

    // Use hardware acceleration
    m_Renderer = SDL_CreateRenderer(m_Window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!m_Renderer) {
        throw std::runtime_error("Failed to create renderer: " + std::string(SDL_GetError()));
    }
}

Window::~Window() {
    if (m_Renderer) SDL_DestroyRenderer(m_Renderer);
    if (m_Window) SDL_DestroyWindow(m_Window);
}

void Window::Clear() {
    SDL_SetRenderDrawColor(m_Renderer, 20, 20, 25, 255); // Dark background
    SDL_RenderClear(m_Renderer);
}

void Window::Present() {
    SDL_RenderPresent(m_Renderer);
}
