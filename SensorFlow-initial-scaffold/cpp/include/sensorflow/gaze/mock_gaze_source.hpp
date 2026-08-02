#pragma once

#include "sensorflow/gaze/gaze_source.hpp"

#include <chrono>
#include <cstdint>

namespace sensorflow::gaze {

class MockGazeSource final : public IGazeSource {
  public:
    MockGazeSource(double width, double height, double rate_hz);

    bool initialize() override;
    [[nodiscard]] std::string_view name() const noexcept override;

    std::optional<GazeSample> next_sample(
        std::chrono::milliseconds timeout) override;

    void shutdown() noexcept override;

  private:
    double width_;
    double height_;
    double rate_hz_;
    bool initialized_{false};
    std::uint64_t sequence_{0};
    std::chrono::steady_clock::time_point started_at_{};
    std::chrono::steady_clock::time_point next_deadline_{};
};

}  // namespace sensorflow::gaze
