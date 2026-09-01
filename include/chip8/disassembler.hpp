/**
 * @file disassembler.hpp
 * @brief Pure CHIP-8 instruction descriptions and linear ROM disassembly.
 */
#pragma once

#include "chip8/compatibility.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace chip8 {

/** Human-readable interpretation of one complete 16-bit opcode. */
struct InstructionDescription {
    std::string mnemonic;
    bool supported{};
};

/** One addressable line produced by the linear ROM disassembler. */
struct DisassemblyLine {
    std::uint16_t address{};
    std::array<std::uint8_t, 2> bytes{};
    std::size_t byte_count{};
    std::string mnemonic;
    bool supported{};
};

/**
 * Describes an opcode using conventional CHIP-8 assembly notation.
 *
 * Profile-dependent instructions name their effective operands or edge behavior. Unsupported
 * encodings are retained as `.word` directives so inspecting arbitrary bytes never hides data.
 */
[[nodiscard]] InstructionDescription
describe_instruction(std::uint16_t opcode, ProfileName profile = ProfileName::chip48);

/**
 * Performs a deterministic linear sweep over ROM bytes beginning at `origin`.
 *
 * A final unpaired byte is emitted as `.byte`. The function throws `std::invalid_argument` if
 * the requested address range cannot be represented by a 16-bit disassembly address.
 */
[[nodiscard]] std::vector<DisassemblyLine>
disassemble_rom(std::span<const std::uint8_t> rom, ProfileName profile = ProfileName::chip48,
                std::uint16_t origin = 0x0200U);

/** Formats one disassembly line as stable, column-aligned text. */
[[nodiscard]] std::string format_disassembly_line(const DisassemblyLine& line);

} // namespace chip8
