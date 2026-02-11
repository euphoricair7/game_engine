#include "core/Engine.h"
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        Engine& engine = Engine::GetInstance();
        engine.Init();
        engine.Run();
    } catch (const std::exception& e) {
        std::cerr << "CRITICAL FAILURE: " << e.what() << std::endl;
        return -1;
    }
    return 0;
}
