/**
 * @file scheduler.hpp
 * @brief Deterministic accounting for CPU cycles and independent 60 Hz timers.
 */
#pragma once

#include <chrono>
#include <cstddef>

namespace chip8 {

/** Work owed by the host after one elapsed-time update. */
struct ScheduledWork {
    std::size_t cpu_cycles{};
    std::size_t timer_ticks{};
};

/**
 * Converts elapsed durations into discrete CPU and timer work without sleeping.
 * Fractional work is retained, preventing drift across irregular render frames.
 */
class Scheduler {
public:
    explicit Scheduler(double cpu_frequency_hz);

    /** Accumulates elapsed time and returns whole work units now due. */
    [[nodiscard]] ScheduledWork advance(std::chrono::nanoseconds elapsed);

    /** Discards accumulated work, used after pause or reset. */
    void reset() noexcept;

    [[nodiscard]] double cpu_frequency_hz() const noexcept {
        return cpu_frequency_hz_;
    }

private:
    double cpu_frequency_hz_;
    double cpu_credit_{};
    double timer_credit_{};
};

} // namespace chip8
