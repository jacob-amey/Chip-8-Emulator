/** @file scheduler_tests.cpp */
#include "chip8/scheduler.hpp"
#include "test_harness.hpp"

#include <chrono>
#include <stdexcept>

using namespace std::chrono_literals;

TEST_CASE("scheduler rejects invalid frequencies and negative elapsed time") {
    CHECK_THROWS_AS(chip8::Scheduler(0.0), std::invalid_argument);
    chip8::Scheduler scheduler(700.0);
    CHECK_THROWS_AS(scheduler.advance(-1ns), std::invalid_argument);
}

TEST_CASE("scheduler accumulates fractional CPU work without frame drift") {
    chip8::Scheduler scheduler(700.0);
    std::size_t cycles = 0U;
    for (int frame = 0; frame < 100; ++frame) {
        cycles += scheduler.advance(1ms).cpu_cycles;
    }
    CHECK(cycles == 70U);
}

TEST_CASE("60 Hz timers remain independent from configured CPU frequency") {
    chip8::Scheduler slow(500.0);
    chip8::Scheduler fast(1200.0);
    const auto slow_work = slow.advance(1000ms);
    const auto fast_work = fast.advance(1000ms);
    CHECK(slow_work.cpu_cycles == 500U);
    CHECK(fast_work.cpu_cycles == 1200U);
    CHECK(slow_work.timer_ticks == 60U);
    CHECK(fast_work.timer_ticks == 60U);
}

TEST_CASE("scheduler reset discards paused fractional credit") {
    chip8::Scheduler scheduler(700.0);
    CHECK(scheduler.advance(1ms).cpu_cycles == 0U);
    scheduler.reset();
    CHECK(scheduler.advance(1ms).cpu_cycles == 0U);
}
