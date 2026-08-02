#include "sensorflow/gaze/mock_gaze_source.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>

namespace {

std::atomic_bool stop_requested{false};

void on_signal(int) {
    stop_requested.store(true);
}

struct Options {
    std::uint64_t samples{300};
    double rate_hz{60.0};
    double width{1920.0};
    double height{1080.0};
};

bool parse_unsigned(const char* text, std::uint64_t& output) {
    try {
        const auto value = std::stoull(text);
        output = value;
        return true;
    } catch (...) {
        return false;
    }
}

bool parse_double(const char* text, double& output) {
    try {
        const auto value = std::stod(text);
        if (value <= 0.0) {
            return false;
        }
        output = value;
        return true;
    } catch (...) {
        return false;
    }
}

void print_usage(std::string_view executable) {
    std::cerr << "Usage: " << executable
              << " [--samples N] [--rate HZ] [--width PX] [--height PX]\n";
}

bool parse_options(const int argc, char* argv[], Options& options) {
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};

        if (argument == "--help" || argument == "-h") {
            print_usage(argv[0]);
            std::exit(EXIT_SUCCESS);
        }

        if (index + 1 >= argc) {
            return false;
        }

        if (argument == "--samples") {
            if (!parse_unsigned(argv[++index], options.samples)) {
                return false;
            }
        } else if (argument == "--rate") {
            if (!parse_double(argv[++index], options.rate_hz)) {
                return false;
            }
        } else if (argument == "--width") {
            if (!parse_double(argv[++index], options.width)) {
                return false;
            }
        } else if (argument == "--height") {
            if (!parse_double(argv[++index], options.height)) {
                return false;
            }
        } else {
            return false;
        }
    }

    return true;
}

void emit_json(const sensorflow::gaze::GazeSample& sample) {
    std::cout << std::fixed << std::setprecision(3)
              << "{\"type\":\"gaze_point\","
              << "\"sequence\":" << sample.sequence << ','
              << "\"timestamp_us\":" << sample.timestamp_us << ','
              << "\"x\":" << sample.x << ','
              << "\"y\":" << sample.y << ','
              << "\"valid\":" << (sample.valid ? "true" : "false")
              << "}\n";
}

}  // namespace

int main(const int argc, char* argv[]) {
    Options options;
    if (!parse_options(argc, argv, options)) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    sensorflow::gaze::MockGazeSource source{
        options.width,
        options.height,
        options.rate_hz,
    };

    if (!source.initialize()) {
        std::cerr << "Failed to initialize gaze source.\n";
        return EXIT_FAILURE;
    }

    std::cerr << "SensorFlow gaze diagnostic started with source: " << source.name()
              << '\n';

    std::uint64_t emitted = 0;
    while (!stop_requested.load() && emitted < options.samples) {
        const auto sample = source.next_sample(std::chrono::milliseconds{1000});
        if (!sample.has_value()) {
            std::cerr << "Gaze sample timeout.\n";
            continue;
        }

        emit_json(*sample);
        ++emitted;
    }

    source.shutdown();
    std::cerr << "SensorFlow gaze diagnostic stopped after " << emitted << " samples.\n";
    return EXIT_SUCCESS;
}
