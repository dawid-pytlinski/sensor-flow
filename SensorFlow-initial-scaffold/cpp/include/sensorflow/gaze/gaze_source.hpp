#pragma once

#include "sensorflow/gaze/gaze_sample.hpp"

#include <chrono>
#include <optional>
#include <string_view>

namespace sensorflow::gaze {

class IGazeSource {
  public:
    virtual ~IGazeSource() = default;

    virtual bool initialize() = 0;
    [[nodiscard]] virtual std::string_view name() const noexcept = 0;

    virtual std::optional<GazeSample> next_sample(
        std::chrono::milliseconds timeout) = 0;

    virtual void shutdown() noexcept = 0;
};

}  // namespace sensorflow::gaze
