/** @file scheduler.cpp */
#include "chip8/scheduler.hpp"

#include <cmath>
#include <stdexcept>

namespace chip8 {

Scheduler::Scheduler(const double cpu_frequency_hz) : cpu_frequency_hz_(cpu_frequency_hz) {
    if (!std::isfinite(cpu_frequency_hz) || cpu_frequency_hz <= 0.0) {
        throw std::invalid_argument("CPU frequency must be a finite positive value");
    }
}

ScheduledWork Scheduler::advance(const std::chrono::nanoseconds elapsed) {
    if (elapsed.count() < 0) {
        throw std::invalid_argument("scheduler elapsed time cannot be negative");
    }

    const auto seconds = std::chrono::duration<double>(elapsed).count();
    cpu_credit_ += seconds * cpu_frequency_hz_;
    timer_credit_ += seconds * 60.0;

    const auto cpu_cycles = static_cast<std::size_t>(std::floor(cpu_credit_));
    const auto timer_ticks = static_cast<std::size_t>(std::floor(timer_credit_));
    cpu_credit_ -= static_cast<double>(cpu_cycles);
    timer_credit_ -= static_cast<double>(timer_ticks);
    return {.cpu_cycles = cpu_cycles, .timer_ticks = timer_ticks};
}

void Scheduler::reset() noexcept {
    cpu_credit_ = 0.0;
    timer_credit_ = 0.0;
}

} // namespace chip8
