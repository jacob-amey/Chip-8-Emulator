/** @file quirk_tests.cpp */
#include "chip8/chip8.hpp"
#include "chip8/compatibility.hpp"
#include "test_harness.hpp"
#include "test_support.hpp"

#include <cstdint>
#include <stdexcept>
#include <vector>

TEST_CASE("profile names parse and expose stable command-line spellings") {
    CHECK(chip8::parse_profile("vip") == chip8::ProfileName::cosmac_vip);
    CHECK(chip8::parse_profile("chip48") == chip8::ProfileName::chip48);
    CHECK(chip8::to_string(chip8::ProfileName::cosmac_vip) == "vip");
    CHECK_THROWS_AS(chip8::parse_profile("unknown"), std::invalid_argument);
}

TEST_CASE("VIP shifts source Vy while CHIP-48 shifts Vx") {
    const auto rom = test::encode({0x6003U, 0x6180U, 0x8016U, 0x6001U, 0x6180U, 0x801EU});
    chip8::Chip8 vip(chip8::ProfileName::cosmac_vip);
    chip8::Chip8 chip48(chip8::ProfileName::chip48);
    vip.load_rom(rom);
    chip48.load_rom(rom);
    for (int index = 0; index < 3; ++index) {
        vip.step();
        chip48.step();
    }
    CHECK(vip.registers()[0] == 0x40U);
    CHECK(vip.registers()[0xF] == 0U);
    CHECK(chip48.registers()[0] == 0x01U);
    CHECK(chip48.registers()[0xF] == 1U);
    for (int index = 0; index < 3; ++index) {
        vip.step();
        chip48.step();
    }
    CHECK(vip.registers()[0] == 0U);
    CHECK(vip.registers()[0xF] == 1U);
    CHECK(chip48.registers()[0] == 2U);
    CHECK(chip48.registers()[0xF] == 0U);
}

TEST_CASE("VIP register transfers increment I while CHIP-48 preserves it") {
    const auto rom = test::encode({0x6001U, 0x6102U, 0xA300U, 0xF155U});
    chip8::Chip8 vip(chip8::ProfileName::cosmac_vip);
    chip8::Chip8 chip48(chip8::ProfileName::chip48);
    vip.load_rom(rom);
    chip48.load_rom(rom);
    for (int index = 0; index < 4; ++index) {
        vip.step();
        chip48.step();
    }
    CHECK(vip.index() == 0x302U);
    CHECK(chip48.index() == 0x300U);
}

TEST_CASE("BNNN offsets with V0 on VIP and opcode-selected Vx on CHIP-48") {
    const auto rom = test::encode({0x6001U, 0x6104U, 0xB123U});
    chip8::Chip8 vip(chip8::ProfileName::cosmac_vip);
    chip8::Chip8 chip48(chip8::ProfileName::chip48);
    vip.load_rom(rom);
    chip48.load_rom(rom);
    for (int index = 0; index < 3; ++index) {
        vip.step();
        chip48.step();
    }
    CHECK(vip.pc() == 0x124U);
    CHECK(chip48.pc() == 0x127U);
}

TEST_CASE("VIP sprites wrap at display edges while CHIP-48 sprites clip") {
    std::vector<std::uint8_t> rom{0x60U, 0x3FU, 0x61U, 0x1FU, 0xA2U,
                                  0x08U, 0xD0U, 0x12U, 0xC0U, 0x80U};
    chip8::Chip8 vip(chip8::ProfileName::cosmac_vip);
    chip8::Chip8 chip48(chip8::ProfileName::chip48);
    vip.load_rom(rom);
    chip48.load_rom(rom);
    for (int index = 0; index < 4; ++index) {
        vip.step();
        chip48.step();
    }
    CHECK(vip.display()[31U * 64U + 63U] == 1U);
    CHECK(vip.display()[31U * 64U] == 1U);
    CHECK(vip.display()[63U] == 1U);
    CHECK(chip48.display()[31U * 64U + 63U] == 1U);
    CHECK(chip48.display()[31U * 64U] == 0U);
    CHECK(chip48.display()[0] == 0U);
}
