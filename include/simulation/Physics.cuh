#pragma once
#include <cstdint>

namespace Physics {
    void InitGPU(int width, int height);
    void CleanupGPU();
    
    // Launch the cellular automata kernel
    // d_textureResource: mapped CUDA resource from OpenGL/SDL texture
    void SimulateFrame(uint32_t* hostGrid, int width, int height, float dt);
}
