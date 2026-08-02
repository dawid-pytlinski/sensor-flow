#include "sensorflow/gaze/mock_gaze_source.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>

int main() {
    sensorflow::gaze::MockGazeSource source{1920.0, 1080.0, 1000.0};

    if (!source.initialize()) {
        std::cerr << "Initialization failed.\n";
        return EXIT_FAILURE;
    }

    const auto first = source.next_sample(std::chrono::milliseconds{100});
    const auto second = source.next_sample(std::chrono::milliseconds{100});

    source.shutdown();

    if (!first || !second) {
        std::cerr << "Expected two samples.\n";
        return EXIT_FAILURE;
    }

    if (first->sequence != 1 || second->sequence != 2) {
        std::cerr << "Unexpected sequence numbers.\n";
        return EXIT_FAILURE;
    }

    if (!first->valid || !second->valid) {
        std::cerr << "Mock samples must be valid.\n";
        return EXIT_FAILURE;
    }

    if (first->x < 0.0 || first->x > 1920.0 || first->y < 0.0 || first->y > 1080.0) {
        std::cerr << "Sample coordinates are outside the configured display.\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
