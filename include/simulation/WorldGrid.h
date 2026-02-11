#pragma once
#include <vector>
#include <cstdint>

class WorldGrid {
public:
    WorldGrid(int width, int height);
    ~WorldGrid() = default;

    void Clear();
    void Set(int x, int y, uint32_t color);
    uint32_t Get(int x, int y) const;
    
    // Direct access for rendering
    const uint32_t* GetData() const { return m_Pixels.data(); }
    uint32_t* GetMutableData() { return m_Pixels.data(); }
    int GetWidth() const { return m_Width; }
    int GetHeight() const { return m_Height; }

    void Update(); // Simulation step

private:
    int m_Width;
    int m_Height;
    std::vector<uint32_t> m_Pixels;
};
