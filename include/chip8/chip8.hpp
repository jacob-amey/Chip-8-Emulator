/**
 * @file chip8.hpp
 * @brief Platform-independent CHIP-8 machine state and instruction execution.
 */
#pragma once

#include "chip8/compatibility.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <random>
#include <span>
#include <stdexcept>
#include <string>

namespace chip8 {

/** Raised when a ROM or opcode would violate a machine invariant. */
class ExecutionError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/** Immutable data emitted before each instruction when tracing is enabled. */
struct TraceEntry {
    std::uint16_t pc{};
    std::uint16_t opcode{};
    std::uint16_t index{};
    std::array<std::uint8_t, 16> registers{};
};

/**
 * Complete CHIP-8 virtual machine, independent of graphics, audio, and real time.
 *
 * The host drives `step()` and `tick_timers()` independently. Tests can inject a
 * byte source for CXNN, while production uses a deterministically seedable PRNG.
 */
class Chip8 {
public:
    static constexpr std::size_t memory_size = 4096;
    static constexpr std::size_t register_count = 16;
    static constexpr std::size_t stack_depth = 16;
    static constexpr std::size_t display_width = 64;
    static constexpr std::size_t display_height = 32;
    static constexpr std::size_t display_size = display_width * display_height;
    static constexpr std::uint16_t program_start = 0x200;
    static constexpr std::uint16_t font_start = 0x050;
    static constexpr std::size_t max_rom_size = memory_size - program_start;

    using RandomByteSource = std::function<std::uint8_t()>;
    using TraceSink = std::function<void(const TraceEntry&)>;

    /** Constructs a reset machine using the selected quirks and PRNG seed. */
    explicit Chip8(ProfileName profile = ProfileName::chip48, std::uint32_t seed = 0xC8U);

    /** Restores power-on state while preserving profile, seed, and callbacks. */
    void reset();

    /** Loads a validated ROM at 0x200 and resets execution state first. */
    void load_rom(std::span<const std::uint8_t> rom);

    /** Fetches, validates, and executes one two-byte instruction. */
    void step();

    /** Decrements delay and sound timers once; hosts call this at exactly 60 Hz. */
    void tick_timers() noexcept;

    /** Updates one hexadecimal keypad key. */
    void set_key(std::uint8_t key, bool pressed);

    /** Replaces the random-byte source; an empty function restores the seeded PRNG. */
    void set_random_byte_source(RandomByteSource source);

    /** Enables or disables pre-instruction trace delivery. */
    void set_trace_sink(TraceSink sink);

    [[nodiscard]] ProfileName profile() const noexcept {
        return profile_;
    }
    [[nodiscard]] const QuirkConfig& quirks() const noexcept {
        return quirks_;
    }
    [[nodiscard]] const std::array<std::uint8_t, memory_size>& memory() const noexcept {
        return memory_;
    }
    [[nodiscard]] const std::array<std::uint8_t, register_count>& registers() const noexcept {
        return registers_;
    }
    [[nodiscard]] const std::array<std::uint8_t, display_size>& display() const noexcept {
        return display_;
    }
    [[nodiscard]] std::uint16_t index() const noexcept {
        return index_;
    }
    [[nodiscard]] std::uint16_t pc() const noexcept {
        return pc_;
    }
    [[nodiscard]] std::uint8_t stack_pointer() const noexcept {
        return stack_pointer_;
    }
    [[nodiscard]] std::uint8_t delay_timer() const noexcept {
        return delay_timer_;
    }
    [[nodiscard]] std::uint8_t sound_timer() const noexcept {
        return sound_timer_;
    }
    [[nodiscard]] bool waiting_for_key() const noexcept {
        return waiting_for_key_;
    }
    [[nodiscard]] std::uint64_t executed_instructions() const noexcept {
        return executed_instructions_;
    }

private:
    [[nodiscard]] std::uint8_t random_byte();
    [[nodiscard]] std::uint16_t fetch_opcode() const;
    void execute(std::uint16_t opcode);
    void draw_sprite(std::uint8_t x_register, std::uint8_t y_register, std::uint8_t height);
    void require_memory_range(std::uint16_t start, std::size_t length,
                              std::string_view operation) const;

    ProfileName profile_;
    QuirkConfig quirks_;
    std::uint32_t seed_;
    std::mt19937 random_engine_;
    std::uniform_int_distribution<unsigned int> byte_distribution_{0U, 255U};
    RandomByteSource random_source_{};
    TraceSink trace_sink_{};

    std::array<std::uint8_t, memory_size> memory_{};
    std::array<std::uint8_t, register_count> registers_{};
    std::array<std::uint16_t, stack_depth> stack_{};
    std::array<std::uint8_t, display_size> display_{};
    std::array<bool, 16> keys_{};
    std::uint16_t index_{};
    std::uint16_t pc_{program_start};
    std::uint8_t stack_pointer_{};
    std::uint8_t delay_timer_{};
    std::uint8_t sound_timer_{};
    bool waiting_for_key_{};
    std::uint64_t executed_instructions_{};
};

} // namespace chip8
