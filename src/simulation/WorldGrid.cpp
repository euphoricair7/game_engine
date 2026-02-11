#include "simulation/WorldGrid.h"
#include <algorithm>
#include <cstring>

WorldGrid::WorldGrid(int width, int height) 
    : m_Width(width), m_Height(height) {
    m_Pixels.resize(width * height, 0); // Initialize to black (0)
}

void WorldGrid::Clear() {
    std::fill(m_Pixels.begin(), m_Pixels.end(), 0);
}

void WorldGrid::Set(int x, int y, uint32_t color) {
    if (x >= 0 && x < m_Width && y >= 0 && y < m_Height) {
        m_Pixels[y * m_Width + x] = color;
    }
}

uint32_t WorldGrid::Get(int x, int y) const {
    if (x >= 0 && x < m_Width && y >= 0 && y < m_Height) {
        return m_Pixels[y * m_Width + x];
    }
    return 0;
}

// Basic particle colors (ABGR format for SDL)
constexpr uint32_t COLOR_EMPTY = 0x00000000;
constexpr uint32_t COLOR_SAND  = 0xFF00CCFF; // Yellowish (A B G R)

void WorldGrid::Update() {
    // Iterate from bottom-up to prevent particles falling instantly to bottom in one frame
    // Note: This is the naive "CPU Army" approach.
    for (int y = m_Height - 2; y >= 0; y--) {
        for (int x = 0; x < m_Width; x++) {
            uint32_t pixel = m_Pixels[y * m_Width + x];
            
            if (pixel == COLOR_SAND) {
                int index = y * m_Width + x;
                int below = (y + 1) * m_Width + x;
                
                // 1. Try to move down
                if (m_Pixels[below] == COLOR_EMPTY) {
                   m_Pixels[below] = COLOR_SAND;
                   m_Pixels[index] = COLOR_EMPTY;
                } 
                // 2. Try move down-left
                else if (x > 0 && m_Pixels[below - 1] == COLOR_EMPTY) {
                   m_Pixels[below - 1] = COLOR_SAND;
                   m_Pixels[index] = COLOR_EMPTY;
                }
                // 3. Try move down-right
                else if (x < m_Width - 1 && m_Pixels[below + 1] == COLOR_EMPTY) {
                   m_Pixels[below + 1] = COLOR_SAND;
                   m_Pixels[index] = COLOR_EMPTY;
                }
            }
        }
    }
}
