#pragma once

#include <cstdint>

namespace sensorflow::gaze {

struct GazeSample {
    std::uint64_t sequence{};
    std::int64_t timestamp_us{};
    double x{};
    double y{};
    bool valid{};
};

}  // namespace sensorflow::gaze
