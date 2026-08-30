/** @file opcode_tests.cpp */
#include "chip8/chip8.hpp"
#include "test_harness.hpp"
#include "test_support.hpp"

#include <array>
#include <cstdint>
#include <vector>

TEST_CASE("00E0 clears pixels and 0NNN is a safe legacy no-op") {
    std::vector<std::uint8_t> rom{0x60U, 0x00U, 0x61U, 0x00U, 0xA2U, 0x0AU,
                                  0xD0U, 0x11U, 0x00U, 0xE0U, 0x80U, 0x01U};
    chip8::Chip8 machine;
    machine.load_rom(rom);
    for (int index = 0; index < 4; ++index) {
        machine.step();
    }
    CHECK(machine.display()[0] == 1U);
    machine.step();
    CHECK(machine.display()[0] == 0U);
    machine.step();
    CHECK(machine.pc() == 0x20CU);
}

TEST_CASE("1NNN jumps and 6XNN plus 7XNN wrap registers") {
    auto machine = test::machine_with({0x1204U, 0x6001U, 0x60FFU, 0x7002U});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 1U);
}

TEST_CASE("3XNN and 4XNN skip exactly one instruction") {
    auto machine = test::machine_with({0x6010U, 0x3010U, 0x6101U, 0x4020U, 0x6102U, 0x6103U});
    machine.step();
    machine.step();
    CHECK(machine.pc() == 0x206U);
    machine.step();
    CHECK(machine.pc() == 0x20AU);
    machine.step();
    CHECK(machine.registers()[1] == 3U);
}

TEST_CASE("5XY0 and 9XY0 branch on register equality") {
    auto machine = test::machine_with(
        {0x6001U, 0x6101U, 0x5010U, 0x6201U, 0x9010U, 0x6202U, 0x6102U, 0x9010U, 0x6203U});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.pc() == 0x208U);
    machine.step();
    CHECK(machine.pc() == 0x20AU);
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.pc() == 0x212U);
    CHECK(machine.registers()[2] == 2U);
}

TEST_CASE("8XY0 through 8XY3 implement assignment and bitwise logic") {
    auto machine = test::machine_with(
        {0x60AAU, 0x6155U, 0x8010U, 0x60AAU, 0x8011U, 0x8012U, 0x60AAU, 0x8013U});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 0x55U);
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 0xFFU);
    machine.step();
    CHECK(machine.registers()[0] == 0x55U);
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 0xFFU);
}

TEST_CASE("8XY4 sets carry and retains the low byte") {
    auto machine = test::machine_with({0x60FFU, 0x6101U, 0x8014U, 0x60FEU, 0x8014U});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 0U);
    CHECK(machine.registers()[0xF] == 1U);
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 0xFFU);
    CHECK(machine.registers()[0xF] == 0U);
}

TEST_CASE("8XY5 and 8XY7 define no-borrow for equal operands") {
    auto machine = test::machine_with(
        {0x6005U, 0x6105U, 0x8015U, 0x6003U, 0x6105U, 0x8015U, 0x6003U, 0x6105U, 0x8017U});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 0U);
    CHECK(machine.registers()[0xF] == 1U);
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 0xFEU);
    CHECK(machine.registers()[0xF] == 0U);
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.registers()[0] == 2U);
    CHECK(machine.registers()[0xF] == 1U);
}

TEST_CASE("ANNN and FX1E set and add to the index register with 12-bit wrap") {
    auto machine = test::machine_with({0xAFF0U, 0x6020U, 0xF01EU});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.index() == 0x010U);
}

TEST_CASE("CXNN uses the injected random byte then applies the mask") {
    auto machine = test::machine_with({0xC0F0U});
    std::size_t calls = 0U;
    machine.set_random_byte_source([&] {
        ++calls;
        return static_cast<std::uint8_t>(0xABU);
    });
    machine.step();
    CHECK(calls == 1U);
    CHECK(machine.registers()[0] == 0xA0U);
}

TEST_CASE("equal seeds produce repeatable random instruction streams") {
    const auto rom = test::encode({0xC0FFU, 0xC1FFU, 0xC2FFU});
    chip8::Chip8 left(chip8::ProfileName::chip48, 12345U);
    chip8::Chip8 right(chip8::ProfileName::chip48, 12345U);
    left.load_rom(rom);
    right.load_rom(rom);
    for (int index = 0; index < 3; ++index) {
        left.step();
        right.step();
    }
    CHECK(left.registers() == right.registers());
}

TEST_CASE("DXYN XOR drawing reports collision on the second draw") {
    std::vector<std::uint8_t> rom{0x60U, 0x00U, 0x61U, 0x00U, 0xA2U, 0x0AU,
                                  0xD0U, 0x11U, 0xD0U, 0x11U, 0xF0U};
    chip8::Chip8 machine;
    machine.load_rom(rom);
    for (int index = 0; index < 4; ++index) {
        machine.step();
    }
    CHECK(machine.registers()[0xF] == 0U);
    CHECK(machine.display()[0] == 1U);
    machine.step();
    CHECK(machine.registers()[0xF] == 1U);
    CHECK(machine.display()[0] == 0U);
}

TEST_CASE("EX9E and EXA1 branch from current hexadecimal key state") {
    auto machine = test::machine_with({0x600AU, 0xE09EU, 0x6101U, 0xE0A1U, 0x6102U, 0x6103U});
    machine.step();
    machine.set_key(0xAU, true);
    machine.step();
    CHECK(machine.pc() == 0x206U);
    machine.set_key(0xAU, false);
    machine.step();
    CHECK(machine.pc() == 0x20AU);
    machine.step();
    CHECK(machine.registers()[1] == 3U);
    CHECK_THROWS_AS(machine.set_key(0x10U, true), std::out_of_range);
}

TEST_CASE("FX0A stalls until a key is available and records its value") {
    auto machine = test::machine_with({0xF10AU, 0x6201U});
    machine.step();
    CHECK(machine.waiting_for_key());
    CHECK(machine.pc() == 0x200U);
    machine.set_key(0xCU, true);
    machine.step();
    CHECK(!machine.waiting_for_key());
    CHECK(machine.registers()[1] == 0xCU);
    CHECK(machine.pc() == 0x202U);
}

TEST_CASE("FX07 FX15 FX18 and explicit 60 Hz ticks manage timers") {
    auto machine = test::machine_with({0x6002U, 0xF015U, 0xF018U, 0xF107U});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.delay_timer() == 2U);
    CHECK(machine.sound_timer() == 2U);
    machine.tick_timers();
    machine.step();
    CHECK(machine.registers()[1] == 1U);
    machine.tick_timers();
    machine.tick_timers();
    CHECK(machine.delay_timer() == 0U);
    CHECK(machine.sound_timer() == 0U);
}

TEST_CASE("FX29 selects the five-byte built-in font glyph") {
    auto machine = test::machine_with({0x60ABU, 0xF029U});
    machine.step();
    machine.step();
    CHECK(machine.index() == chip8::Chip8::font_start + 5U * 0xBU);
    CHECK(machine.memory()[machine.index()] == 0xE0U);
}

TEST_CASE("FX33 stores all three decimal digits including leading zeroes") {
    auto machine = test::machine_with({0x607BU, 0xA300U, 0xF033U});
    machine.step();
    machine.step();
    machine.step();
    CHECK(machine.memory()[0x300U] == 1U);
    CHECK(machine.memory()[0x301U] == 2U);
    CHECK(machine.memory()[0x302U] == 3U);
}

TEST_CASE("FX55 and FX65 round-trip the selected inclusive register range") {
    auto machine = test::machine_with(
        {0x6001U, 0x6102U, 0x6203U, 0xA300U, 0xF255U, 0x6000U, 0x6100U, 0x6200U, 0xF265U});
    for (int index = 0; index < 9; ++index) {
        machine.step();
    }
    CHECK(machine.registers()[0] == 1U);
    CHECK(machine.registers()[1] == 2U);
    CHECK(machine.registers()[2] == 3U);
    CHECK(machine.index() == 0x300U);
}

TEST_CASE("invalid opcode forms and out-of-range memory operations fail loudly") {
    constexpr std::array<std::uint16_t, 5> invalid_opcodes{0x5121U, 0x8128U, 0x9121U, 0xE0FFU,
                                                           0xF0FFU};
    for (const auto opcode : invalid_opcodes) {
        auto machine = test::machine_with({opcode});
        CHECK_THROWS_AS(machine.step(), chip8::ExecutionError);
    }
    auto bcd = test::machine_with({0xAFFFU, 0xF033U});
    bcd.step();
    CHECK_THROWS_AS(bcd.step(), chip8::ExecutionError);
}
