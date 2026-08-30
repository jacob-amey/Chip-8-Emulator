/**
 * @file chip8_fuzz.cpp
 * @brief Deterministic libFuzzer boundary for ROM loading and instruction execution.
 */
#include "chip8/chip8.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

namespace {

constexpr std::size_t maximum_steps = 512U;

std::uint32_t hash_seed(const std::span<const std::uint8_t> bytes) noexcept {
    // FNV-1a turns each generated ROM into a stable PRNG stream without sharing global state
    // between libFuzzer iterations.
    std::uint32_t hash = 2'166'136'261U;
    for (const auto byte : bytes) {
        hash ^= byte;
        hash *= 16'777'619U;
    }
    return hash;
}

void update_keys(chip8::Chip8& machine, const std::span<const std::uint8_t> bytes,
                 const std::size_t step) {
    for (std::uint8_t key = 0U; key < 16U; ++key) {
        const auto index = (step + static_cast<std::size_t>(key)) % bytes.size();
        const auto mask = static_cast<std::uint8_t>(1U << (key % 8U));
        machine.set_key(key, (bytes[index] & mask) != 0U);
    }
}

void exercise_profile(const std::span<const std::uint8_t> bytes, const chip8::ProfileName profile) {
    chip8::Chip8 machine(profile, hash_seed(bytes));
    std::size_t random_index = 0U;
    machine.set_random_byte_source([bytes, &random_index] {
        const auto value = bytes[random_index % bytes.size()];
        ++random_index;
        return value;
    });
    machine.load_rom(bytes);

    const auto step_budget = std::min(maximum_steps, 32U + bytes.size() * 2U);
    try {
        for (std::size_t step = 0U; step < step_budget; ++step) {
            // Periodic host input changes allow FX0A to both wait and resume while remaining
            // completely derived from the fuzzer input.
            if (step % 8U == 0U) {
                update_keys(machine, bytes, step);
                machine.tick_timers();
            }
            machine.step();
        }
    } catch (const chip8::ExecutionError&) {
        // Invalid opcodes and machine-boundary violations are deliberate, safe outcomes for
        // arbitrary bytes. Sanitizer failures, hangs, and other exceptions remain crashes.
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, const std::size_t size) {
    if (size == 0U || size > chip8::Chip8::max_rom_size) {
        return 0;
    }

    const std::span<const std::uint8_t> bytes(data, size);
    exercise_profile(bytes, chip8::ProfileName::chip48);
    exercise_profile(bytes, chip8::ProfileName::cosmac_vip);
    return 0;
}
