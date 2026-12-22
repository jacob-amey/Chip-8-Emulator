/** @file bytepong_tests.cpp */
#include "chip8/bytepong_program.hpp"
#include "chip8/chip8.hpp"
#include "chip8/rom_builder.hpp"
#include "chip8/rom_loader.hpp"
#include "test_harness.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace {

std::size_t display_hash(const chip8::Chip8& machine) {
    std::size_t hash = 1469598103934665603ULL;
    for (const auto pixel : machine.display()) {
        hash ^= pixel;
        hash *= 1099511628211ULL;
    }
    return hash;
}

template <std::size_t Height>
bool sprite_matches(const chip8::Chip8& machine, const std::size_t x, const std::size_t y,
                    const std::array<std::uint8_t, Height>& rows) {
    for (std::size_t row = 0U; row < Height; ++row) {
        for (std::size_t bit = 0U; bit < 8U; ++bit) {
            const auto expected = static_cast<std::uint8_t>(
                (static_cast<unsigned int>(rows[row]) >> (7U - bit)) & 0x01U);
            if (machine.display()[(y + row) * chip8::Chip8::display_width + x + bit] != expected) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE("ROM builder rejects duplicate and unresolved labels") {
    chip8::rom::RomBuilder duplicate;
    duplicate.label("same");
    CHECK_THROWS_AS(duplicate.label("same"), std::invalid_argument);

    chip8::rom::RomBuilder unresolved;
    unresolved.address_instruction(0x1000U, "missing");
    CHECK_THROWS_AS(unresolved.finish(), std::logic_error);
}

TEST_CASE("ROM builder resolves forward labels to absolute CHIP-8 addresses") {
    chip8::rom::RomBuilder builder;
    builder.address_instruction(0x1000U, "target");
    builder.instruction(0x00E0U);
    builder.label("target");
    builder.instruction(0x00EEU);
    CHECK(builder.finish() ==
          std::vector<std::uint8_t>({0x12U, 0x04U, 0x00U, 0xE0U, 0x00U, 0xEEU}));
}

TEST_CASE("BytePong generation is deterministic and matches the committed ROM") {
    const auto first = chip8::bytepong::build_rom();
    const auto second = chip8::bytepong::build_rom();
    CHECK(first == second);
    CHECK(first.size() > 150U);
    CHECK(first.size() <= chip8::Chip8::max_rom_size);
    const auto generated = chip8::load_rom_file(BYTEPONG_GENERATED_ROM);
    const auto committed = chip8::load_rom_file(BYTEPONG_COMMITTED_ROM);
    CHECK(first == generated);
    CHECK(first == committed);
}

TEST_CASE("BytePong deterministic smoke execution animates a meaningful display") {
    chip8::Chip8 machine(chip8::ProfileName::chip48, 7U);
    const auto rom = chip8::bytepong::build_rom();
    machine.load_rom(rom);
    std::set<std::size_t> frames;
    std::size_t maximum_lit = 0U;
    bool delay_timer_observed = false;
    bool sound_timer_observed = false;
    bool score_change_observed = false;

    for (std::size_t cycle = 0; cycle < 8'000U; ++cycle) {
        machine.step();
        delay_timer_observed = delay_timer_observed || machine.delay_timer() > 0U;
        sound_timer_observed = sound_timer_observed || machine.sound_timer() > 0U;
        score_change_observed =
            score_change_observed || machine.registers()[8] > 0U || machine.registers()[9] > 0U;
        if (cycle % 12U == 0U) {
            machine.tick_timers();
            frames.insert(display_hash(machine));
            const auto lit = static_cast<std::size_t>(
                std::ranges::count(machine.display(), static_cast<std::uint8_t>(1U)));
            maximum_lit = std::max(maximum_lit, lit);
        }
    }
    CHECK(frames.size() >= 8U);
    CHECK(maximum_lit >= 30U);
    CHECK(delay_timer_observed);
    CHECK(sound_timer_observed);
    CHECK(score_change_observed);
    CHECK(machine.executed_instructions() == 8'000U);
}

TEST_CASE("BytePong retains a stable court between gameplay updates") {
    chip8::Chip8 machine(chip8::ProfileName::chip48, 7U);
    machine.load_rom(chip8::bytepong::build_rom());
    bool complete_frame_observed = false;
    std::size_t minimum_lit_after_complete_frame = chip8::Chip8::display_size;

    for (std::size_t cycle = 0U; cycle < 2'000U; ++cycle) {
        machine.step();
        if (cycle % 12U == 0U) {
            machine.tick_timers();
        }
        const auto lit = static_cast<std::size_t>(
            std::ranges::count(machine.display(), static_cast<std::uint8_t>(1U)));
        // Once the initial court is visible, ordinary animation must never expose a cleared or
        // substantially incomplete display to a renderer between CHIP-8 instructions.
        complete_frame_observed = complete_frame_observed || lit >= 30U;
        if (complete_frame_observed) {
            minimum_lit_after_complete_frame = std::min(minimum_lit_after_complete_frame, lit);
        }
    }

    CHECK(complete_frame_observed);
    CHECK(minimum_lit_after_complete_frame >= 20U);
}

TEST_CASE("BytePong keeps its top HUD compact and spans the field divider") {
    chip8::Chip8 machine(chip8::ProfileName::chip48, 7U);
    machine.load_rom(chip8::bytepong::build_rom());

    // Timer ticks are deliberately withheld so initialization completes while all moving
    // sprites remain at their serve positions.
    for (std::size_t cycle = 0U; cycle < 100U; ++cycle) {
        machine.step();
    }

    for (std::size_t y = 0U; y < chip8::Chip8::display_height; ++y) {
        // The serve ball occupies the divider's otherwise empty row-15 gap. XOR erasure
        // restores that gap as soon as movement begins.
        const auto expected = static_cast<std::uint8_t>(y % 2U == 0U || y == 15U);
        CHECK(machine.display()[y * chip8::Chip8::display_width + 31U] == expected);
    }

    // The score glyphs are centered independently in their halves and occupy the top five
    // rows. A pixel-exact scan also proves the removed labels cannot consume playfield space.
    constexpr std::array<std::uint8_t, 5> zero{0xF0U, 0x90U, 0x90U, 0x90U, 0xF0U};
    CHECK(sprite_matches(machine, 13U, 1U, zero));
    CHECK(sprite_matches(machine, 46U, 1U, zero));
    for (std::size_t y = 1U; y <= 5U; ++y) {
        for (std::size_t x = 0U; x < chip8::Chip8::display_width; ++x) {
            std::uint8_t expected = 0U;
            if (x == 31U) {
                expected = static_cast<std::uint8_t>(y % 2U == 0U);
            } else if (x >= 13U && x < 21U) {
                expected = static_cast<std::uint8_t>(
                    (static_cast<unsigned int>(zero[y - 1U]) >> (7U - (x - 13U))) & 0x01U);
            } else if (x >= 46U && x < 54U) {
                expected = static_cast<std::uint8_t>(
                    (static_cast<unsigned int>(zero[y - 1U]) >> (7U - (x - 46U))) & 0x01U);
            }
            CHECK(machine.display()[y * chip8::Chip8::display_width + x] == expected);
        }
    }
}

TEST_CASE("BytePong CPU opponent moves without second-player input") {
    chip8::Chip8 machine(chip8::ProfileName::chip48, 7U);
    machine.load_rom(chip8::bytepong::build_rom());
    bool cpu_movement_observed = false;

    for (std::size_t cycle = 0U; cycle < 2'000U; ++cycle) {
        machine.step();
        if (cycle % 12U == 0U) {
            machine.tick_timers();
        }
        cpu_movement_observed = cpu_movement_observed || machine.registers()[3] != 12U;
    }

    CHECK(cpu_movement_observed);
    CHECK(machine.registers()[3] <= 27U);
    CHECK(machine.registers()[2] == 12U);
}

TEST_CASE("BytePong reads keypad state and reset restores both scores") {
    chip8::Chip8 machine;
    const auto rom = chip8::bytepong::build_rom();
    machine.load_rom(rom);
    machine.set_key(0x4U, true); // Left paddle down.
    for (std::size_t cycle = 0; cycle < 500U; ++cycle) {
        machine.step();
        if (cycle % 12U == 0U) {
            machine.tick_timers();
        }
    }
    CHECK(machine.registers()[2] > 12U);
    machine.set_key(0x4U, false);
    machine.set_key(0x0U, true);
    for (std::size_t cycle = 0; cycle < 150U; ++cycle) {
        machine.step();
        if (cycle % 12U == 0U) {
            machine.tick_timers();
        }
    }
    CHECK(machine.registers()[8] == 0U);
    CHECK(machine.registers()[9] == 0U);
}
