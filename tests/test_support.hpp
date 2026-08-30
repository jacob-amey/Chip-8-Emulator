/** @file test_support.hpp */
#pragma once

#include "chip8/chip8.hpp"

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace test {

inline std::vector<std::uint8_t> encode(const std::initializer_list<std::uint16_t> opcodes) {
    std::vector<std::uint8_t> rom;
    rom.reserve(opcodes.size() * 2U);
    for (const auto opcode : opcodes) {
        rom.push_back(static_cast<std::uint8_t>(opcode >> 8U));
        rom.push_back(static_cast<std::uint8_t>(opcode & 0xFFU));
    }
    return rom;
}

inline chip8::Chip8 machine_with(const std::initializer_list<std::uint16_t> opcodes,
                                 const chip8::ProfileName profile = chip8::ProfileName::chip48) {
    chip8::Chip8 machine(profile);
    const auto rom = encode(opcodes);
    machine.load_rom(rom);
    return machine;
}

} // namespace test
