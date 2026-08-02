#include "sensorflow/gaze/mock_gaze_source.hpp"

#include <algorithm>
#include <cmath>
#include <thread>

namespace sensorflow::gaze {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

MockGazeSource::MockGazeSource(const double width, const double height, const double rate_hz)
    : width_(std::max(width, 1.0)),
      height_(std::max(height, 1.0)),
      rate_hz_(std::max(rate_hz, 1.0)) {}

bool MockGazeSource::initialize() {
    sequence_ = 0;
    started_at_ = std::chrono::steady_clock::now();
    next_deadline_ = started_at_;
    initialized_ = true;
    return true;
}

std::string_view MockGazeSource::name() const noexcept {
    return "mock";
}

std::optional<GazeSample> MockGazeSource::next_sample(
    const std::chrono::milliseconds timeout) {
    if (!initialized_) {
        return std::nullopt;
    }

    const auto period = std::chrono::duration<double>(1.0 / rate_hz_);
    next_deadline_ +=
        std::chrono::duration_cast<std::chrono::steady_clock::duration>(period);

    const auto now = std::chrono::steady_clock::now();
    if (next_deadline_ > now) {
        const auto wait = next_deadline_ - now;
        if (wait > timeout) {
            return std::nullopt;
        }
        std::this_thread::sleep_until(next_deadline_);
    }

    const auto sample_time = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration<double>(sample_time - started_at_).count();

    // Deterministic Lissajous path that exercises both axes.
    const double normalized_x = 0.5 + 0.45 * std::sin(2.0 * kPi * 0.21 * elapsed);
    const double normalized_y = 0.5 + 0.40 * std::sin(2.0 * kPi * 0.34 * elapsed + kPi / 3.0);

    GazeSample sample;
    sample.sequence = ++sequence_;
    sample.timestamp_us =
        std::chrono::duration_cast<std::chrono::microseconds>(
            sample_time.time_since_epoch())
            .count();
    sample.x = normalized_x * width_;
    sample.y = normalized_y * height_;
    sample.valid = true;
    return sample;
}

void MockGazeSource::shutdown() noexcept {
    initialized_ = false;
}

}  // namespace sensorflow::gaze
