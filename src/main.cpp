#include "core/Engine.h"
#include <iostream>

// ── Force the OS / driver to use the dedicated GPU (NVIDIA or AMD) ──
// These exported symbols are read by the driver at load time.
#ifdef _WIN32
extern "C" {
    __declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

int main() {
    try {
        Engine::GameEngine engine(1280, 720, "Planet Engine Cardinal");
        engine.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        std::cerr << "Hint: If OpenGL fails, use run_game_fallback.bat for Mesa software rendering." << std::endl;
        return -1;
    }
    return 0;
}
