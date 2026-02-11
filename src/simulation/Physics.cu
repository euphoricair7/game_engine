#include "simulation/Physics.cuh"
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include <iostream>

// Helper check
#define CUDA_CHECK(call) \
    { \
        cudaError_t err = call; \
        if (err != cudaSuccess) { \
            std::cerr << "CUDA Error: " << cudaGetErrorString(err) << " at " << __FILE__ << ":" << __LINE__ << std::endl; \
        } \
    }

// Device pointers
uint32_t* d_gridIn = nullptr;  // Read-only for current frame
uint32_t* d_gridOut = nullptr; // Write-only (atomics)

namespace Physics {

// Colors
constexpr uint32_t COLOR_EMPTY = 0x00000000;
constexpr uint32_t COLOR_SAND  = 0xFF00CCFF; 
constexpr uint32_t COLOR_WATER = 0xFFFF0000; 
constexpr uint32_t COLOR_FIRE  = 0xFF0000FF; 

// Initialized to valid pointer later
__constant__ int c_width;
__constant__ int c_height;

// Utility to inspect input (Read-Only)
__device__ inline uint32_t get_input(const uint32_t* data, int x, int y) {
    if (x < 0 || x >= c_width || y < 0 || y >= c_height) return 1; // Treat bounds as solid/occupied? Or return 0? Standard boundary = Solid Wall usually.
    return data[y * c_width + x];
}

// Utility to try movement
__device__ inline bool try_move(uint32_t* output, int targetIdx, uint32_t particle) {
    // Attempt to claim the spot. Assumes output was cleared to COLOR_EMPTY.
    // atomicCAS(addr, compare, val) -> requires type casting to unsigned long long if 64bit or atomicExch? 
    // uint32_t is supported by atomicCAS.
    
    // We only move if the target is currently EMPTY in the OUTPUT buffer too (contention check)
    // Actually, atomicCAS does that check for us.
    // If output[targetIdx] == COLOR_EMPTY, set it to particle.
    // Return true if we assumed the spot (old val was EMPTY).
    
    uint32_t old = atomicCAS(&output[targetIdx], COLOR_EMPTY, particle);
    return (old == COLOR_EMPTY);
}

__global__ void physics_kernel(const uint32_t* input, uint32_t* output, uint32_t randSeed) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;

    if (x >= c_width || y >= c_height) return;

    int idx = y * c_width + x;
    uint32_t pixel = input[idx];

    if (pixel == COLOR_EMPTY) return;

    // Pseudo-random for variety
    uint32_t noise = (x * 12351 + y * 91261 + randSeed * 1231) ^ pixel;
    bool randBool = (noise % 2) == 0;

    bool moved = false;

    // 1. SAND
    if (pixel == COLOR_SAND) {
        int below = (y + 1) * c_width + x;
        int belowLeft = (y + 1) * c_width + (x - 1);
        int belowRight = (y + 1) * c_width + (x + 1);

        // Check Input first (Collision Detection)
        // Check Bottom
        if (y < c_height - 1 && input[below] == COLOR_EMPTY) {
            if (try_move(output, below, pixel)) moved = true;
        }
        // Check Bottom-Left / Bottom-Right (Randomized preference)
        if (!moved && y < c_height - 1) {
            bool tryLeft = randBool;
            int first  = tryLeft ? belowLeft : belowRight;
            int second = tryLeft ? belowRight : belowLeft;
            int firstX = tryLeft ? x - 1 : x + 1;
            int secondX = tryLeft ? x + 1 : x - 1;

            if (firstX >= 0 && firstX < c_width && input[first] == COLOR_EMPTY) {
                if (try_move(output, first, pixel)) moved = true;
            }
            if (!moved && secondX >= 0 && secondX < c_width && input[second] == COLOR_EMPTY) {
                if (try_move(output, second, pixel)) moved = true;
            }
        }
    }
    // 2. WATER
    else if (pixel == COLOR_WATER) {
        int below = (y + 1) * c_width + x;
        int left  = y * c_width + (x - 1);
        int right = y * c_width + (x + 1);

        // Gravity
        if (y < c_height - 1 && input[below] == COLOR_EMPTY) {
            if (try_move(output, below, pixel)) moved = true;
        }
        // Horizontal Flow
        if (!moved) {
            bool tryLeft = randBool;
            int first  = tryLeft ? left : right;
            int second = tryLeft ? right : left;
            int firstX = tryLeft ? x - 1 : x + 1;
            int secondX = tryLeft ? x + 1 : x - 1;

            if (firstX >= 0 && firstX < c_width && input[first] == COLOR_EMPTY) {
                 if (try_move(output, first, pixel)) moved = true;
            }
            if (!moved && secondX >= 0 && secondX < c_width && input[second] == COLOR_EMPTY) {
                 if (try_move(output, second, pixel)) moved = true;
            }
        }
    }
    // 3. FIRE
    else if (pixel == COLOR_FIRE) {
        if (noise % 15 == 0) {
            // Decay
            moved = true; // Effectively "moved" into oblivion (didn't write to output)
        } else {
            // Rise
            int above = (y - 1) * c_width + x;
            if (y > 0 && input[above] == COLOR_EMPTY) {
               if (try_move(output, above, pixel)) moved = true;
            }
            // Wiggle
            if (!moved && y > 0) {
                 int aboveLeft = (y - 1) * c_width + (x - 1);
                 int aboveRight = (y - 1) * c_width + (x + 1);
                 // ... simplify
            }
        }
    }

    // Default: If not moved, stay put.
    // Write into output at (x,y) IF it's empty.
    // Since we only move INTO empty slots, (x,y) *should* be empty unless someone else moved IN here.
    // BUT: In the "Traffic Jam" logic (Double Buffer), (x,y) in OUTPUT is empty initially. 
    // If I moved, I wrote to new pos.
    // If I didn't move, I write to old pos.
    // Wait, what if someone from Above moved into (x,y)?
    // They checked `input[(x,y)]` which was ME (Occupied). So they didn't move here.
    // So (x,y) is reserved for Me.
    if (!moved) {
        atomicExch(&output[idx], pixel); // Use Exch just in case, but simple write is likely safe given logic
    }
}

void InitGPU(int width, int height) {
    CUDA_CHECK(cudaMalloc(&d_gridIn, width * height * sizeof(uint32_t)));
    CUDA_CHECK(cudaMalloc(&d_gridOut, width * height * sizeof(uint32_t)));
    
    // Set constants
    CUDA_CHECK(cudaMemcpyToSymbol(c_width, &width, sizeof(int)));
    CUDA_CHECK(cudaMemcpyToSymbol(c_height, &height, sizeof(int)));

    std::cout << "GPU Initialized: " << width << "x" << height << " buffers allocated." << std::endl;
}

void CleanupGPU() {
    if (d_gridIn) cudaFree(d_gridIn);
    if (d_gridOut) cudaFree(d_gridOut);
}

void SimulateFrame(uint32_t* hostGrid, int width, int height, float dt) {
    static uint32_t frameCount = 0;
    frameCount++;

    // 1. Copy Host -> Device (Input Buffer)
    // NOTE: This overwrites whatever was in d_gridIn. 
    // This allows the CPU (Mouse input) to inject matter.
    CUDA_CHECK(cudaMemcpy(d_gridIn, hostGrid, width * height * sizeof(uint32_t), cudaMemcpyHostToDevice));

    // 2. Clear Output Buffer
    CUDA_CHECK(cudaMemset(d_gridOut, 0, width * height * sizeof(uint32_t)));

    // 3. Launch Kernel
    dim3 blockSize(16, 16);
    dim3 gridSize((width + blockSize.x - 1) / blockSize.x, (height + blockSize.y - 1) / blockSize.y);
    
    physics_kernel<<<gridSize, blockSize>>>(d_gridIn, d_gridOut, frameCount);
    CUDA_CHECK(cudaGetLastError());
    
    // 4. Sync
    CUDA_CHECK(cudaDeviceSynchronize());

    // 5. Copy Device (Output) -> Host
    CUDA_CHECK(cudaMemcpy(hostGrid, d_gridOut, width * height * sizeof(uint32_t), cudaMemcpyDeviceToHost));
}

}
