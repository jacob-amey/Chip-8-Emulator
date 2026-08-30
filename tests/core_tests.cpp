/** @file core_tests.cpp */
#include "chip8/chip8.hpp"
#include "chip8/rom_loader.hpp"
#include "test_harness.hpp"
#include "test_support.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

TEST_CASE("reset establishes the documented machine state and font") {
    chip8::Chip8 machine;
    CHECK(machine.pc() == chip8::Chip8::program_start);
    CHECK(machine.index() == 0U);
    CHECK(machine.stack_pointer() == 0U);
    CHECK(machine.delay_timer() == 0U);
    CHECK(machine.sound_timer() == 0U);
    CHECK(std::ranges::all_of(machine.registers(), [](const auto value) { return value == 0U; }));
    CHECK(std::ranges::all_of(machine.display(), [](const auto value) { return value == 0U; }));
    CHECK(machine.memory()[chip8::Chip8::font_start] == 0xF0U);
    CHECK(machine.memory()[chip8::Chip8::font_start + 79U] == 0x80U);
}

TEST_CASE("ROM loading starts at 0x200 and rejects invalid boundaries") {
    chip8::Chip8 machine;
    const std::array<std::uint8_t, 4> rom{0x60U, 0x2AU, 0x70U, 0x01U};
    machine.load_rom(rom);
    CHECK(machine.memory()[0x200U] == 0x60U);
    CHECK(machine.memory()[0x203U] == 0x01U);
    machine.step();
    CHECK(machine.registers()[0] == 0x2AU);

    const std::vector<std::uint8_t> oversized(chip8::Chip8::max_rom_size + 1U, 0U);
    CHECK_THROWS_AS(machine.load_rom({}), chip8::ExecutionError);
    CHECK_THROWS_AS(machine.load_rom(oversized), chip8::ExecutionError);
}

TEST_CASE("loading another ROM clears transient machine state") {
    auto machine = test::machine_with({0x60FFU, 0xF015U});
    machine.step();
    machine.step();
    CHECK(machine.delay_timer() == 0xFFU);
    const auto replacement = test::encode({0x6001U});
    machine.load_rom(replacement);
    CHECK(machine.delay_timer() == 0U);
    CHECK(machine.registers()[0] == 0U);
    CHECK(machine.pc() == 0x200U);
}

TEST_CASE("file ROM loader distinguishes missing empty and oversized inputs") {
    const auto base = std::filesystem::current_path() / "rom-loader-test";
    std::filesystem::remove_all(base);
    std::filesystem::create_directories(base);
    struct Cleanup {
        std::filesystem::path path;
        ~Cleanup() {
            std::filesystem::remove_all(path);
        }
    } cleanup{base};

    CHECK_THROWS_AS(chip8::load_rom_file(base / "missing.ch8"), chip8::RomError);
    {
        std::ofstream empty(base / "empty.ch8", std::ios::binary);
    }
    CHECK_THROWS_AS(chip8::load_rom_file(base / "empty.ch8"), chip8::RomError);
    {
        std::ofstream large(base / "large.ch8", std::ios::binary);
        const std::vector<char> bytes(chip8::Chip8::max_rom_size + 1U, '\0');
        large.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    CHECK_THROWS_AS(chip8::load_rom_file(base / "large.ch8"), chip8::RomError);
    {
        std::ofstream valid(base / "valid.ch8", std::ios::binary);
        valid.put(static_cast<char>(0x00));
        valid.put(static_cast<char>(0xE0));
    }
    const auto loaded = chip8::load_rom_file(base / "valid.ch8");
    CHECK(loaded == std::vector<std::uint8_t>({0x00U, 0xE0U}));
}

TEST_CASE("calls and returns preserve the next program counter") {
    auto machine = test::machine_with({0x2206U, 0x6001U, 0x120AU, 0x6002U, 0x00EEU, 0x120AU});
    machine.step();
    CHECK(machine.pc() == 0x206U);
    CHECK(machine.stack_pointer() == 1U);
    machine.step();
    CHECK(machine.registers()[0] == 2U);
    machine.step();
    CHECK(machine.pc() == 0x202U);
    CHECK(machine.stack_pointer() == 0U);
    machine.step();
    CHECK(machine.registers()[0] == 1U);
}

TEST_CASE("stack overflow and underflow are explicit execution errors") {
    auto underflow = test::machine_with({0x00EEU});
    CHECK_THROWS_AS(underflow.step(), chip8::ExecutionError);

    auto overflow = test::machine_with({0x2200U});
    for (std::size_t depth = 0U; depth < chip8::Chip8::stack_depth; ++depth) {
        overflow.step();
    }
    CHECK(overflow.stack_pointer() == chip8::Chip8::stack_depth);
    CHECK_THROWS_AS(overflow.step(), chip8::ExecutionError);
}

TEST_CASE("trace callbacks observe pre-instruction state without changing execution") {
    auto machine = test::machine_with({0x6042U});
    chip8::TraceEntry entry;
    std::size_t calls = 0U;
    machine.set_trace_sink([&](const auto& trace) {
        entry = trace;
        ++calls;
    });
    machine.step();
    CHECK(calls == 1U);
    CHECK(entry.pc == 0x200U);
    CHECK(entry.opcode == 0x6042U);
    CHECK(entry.registers[0] == 0U);
    CHECK(machine.registers()[0] == 0x42U);
}

TEST_CASE("fetching beyond the final complete memory word is rejected") {
    // BFFF + V0=0 reaches the last byte, where a two-byte fetch is impossible.
    auto machine = test::machine_with({0xBFFFU}, chip8::ProfileName::cosmac_vip);
    machine.step();
    CHECK(machine.pc() == 0x0FFFU);
    CHECK_THROWS_AS(machine.step(), chip8::ExecutionError);
}
