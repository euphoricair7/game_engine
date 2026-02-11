cmake_minimum_required(VERSION 3.14)
project(NeoRetroEngine LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Modules for finding packages
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Update 1: Use FetchContent for SDL2
include(FetchContent)

FetchContent_Declare(
  SDL2
  URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.0/SDL2-2.30.0.tar.gz
)

FetchContent_MakeAvailable(SDL2)

# Dependencies
find_package(OpenMP)

# Optional CUDA
find_package(CUDAToolkit)

if(CUDAToolkit_FOUND)
    enable_language(CUDA)
    message(STATUS "CUDA Found! GPU Go Brr mode enabled.")
    target_compile_definitions(${PROJECT_NAME} PRIVATE USE_CUDA)
else()
    message(WARNING "CUDA NOT FOUND. We are in CPU-only fallback mode.")
endif()

# Includes
include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${SDL2_SOURCE_DIR}/include 
)

# Sources
file(GLOB_RECURSE SOURCES "src/*.cpp")

if(CUDAToolkit_FOUND)
    file(GLOB_RECURSE CUDA_SOURCES "src/*.cu")
    list(APPEND SOURCES ${CUDA_SOURCES})
endif()

# Executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Libraries
if(CUDAToolkit_FOUND)
    target_link_libraries(${PROJECT_NAME} PRIVATE CUDA::cudart)
endif()

if(OpenMP_CXX_FOUND)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenMP::OpenMP_CXX)
endif()

# Link against the SDL2 target from FetchContent
# Note: SDL2-static target is usually created by CMake logic in SDL2 source
#       But often just SDL2::SDL2 or SDL2::SDL2-static works.
#       Let's try SDL2::SDL2 first, or check if SDL2_LIBRARIES is populated (unlikely with FetchContent directly).
#       Actually, easier to just link SDL2::SDL2 usually.
target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2)
