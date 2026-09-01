/** @file disassembler.cpp */
#include "chip8/disassembler.hpp"

#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace chip8 {
namespace {

[[nodiscard]] std::string hex_value(const std::uint16_t value, const int width) {
    std::ostringstream output;
    output << "0x" << std::uppercase << std::hex << std::setw(width) << std::setfill('0') << value;
    return output.str();
}

[[nodiscard]] std::string register_name(const std::uint8_t index) {
    std::ostringstream output;
    output << 'V' << std::uppercase << std::hex << static_cast<unsigned int>(index);
    return output.str();
}

[[nodiscard]] InstructionDescription unsupported(const std::uint16_t opcode) {
    return {.mnemonic = ".word " + hex_value(opcode, 4) + " ; unsupported", .supported = false};
}

} // namespace

InstructionDescription describe_instruction(const std::uint16_t opcode, const ProfileName profile) {
    const auto family = static_cast<std::uint8_t>((opcode & 0xF000U) >> 12U);
    const auto x = static_cast<std::uint8_t>((opcode & 0x0F00U) >> 8U);
    const auto y = static_cast<std::uint8_t>((opcode & 0x00F0U) >> 4U);
    const auto n = static_cast<std::uint8_t>(opcode & 0x000FU);
    const auto byte = static_cast<std::uint8_t>(opcode & 0x00FFU);
    const auto address = static_cast<std::uint16_t>(opcode & 0x0FFFU);
    const auto vx = register_name(x);
    const auto vy = register_name(y);
    const auto quirks = quirks_for(profile);

    switch (family) {
    case 0x0:
        if (opcode == 0x00E0U) {
            return {.mnemonic = "CLS", .supported = true};
        }
        if (opcode == 0x00EEU) {
            return {.mnemonic = "RET", .supported = true};
        }
        return {.mnemonic = "SYS " + hex_value(address, 3), .supported = true};
    case 0x1:
        return {.mnemonic = "JP " + hex_value(address, 3), .supported = true};
    case 0x2:
        return {.mnemonic = "CALL " + hex_value(address, 3), .supported = true};
    case 0x3:
        return {.mnemonic = "SE " + vx + ", " + hex_value(byte, 2), .supported = true};
    case 0x4:
        return {.mnemonic = "SNE " + vx + ", " + hex_value(byte, 2), .supported = true};
    case 0x5:
        return n == 0U
                   ? InstructionDescription{.mnemonic = "SE " + vx + ", " + vy, .supported = true}
                   : unsupported(opcode);
    case 0x6:
        return {.mnemonic = "LD " + vx + ", " + hex_value(byte, 2), .supported = true};
    case 0x7:
        return {.mnemonic = "ADD " + vx + ", " + hex_value(byte, 2), .supported = true};
    case 0x8:
        switch (n) {
        case 0x0:
            return {.mnemonic = "LD " + vx + ", " + vy, .supported = true};
        case 0x1:
            return {.mnemonic = "OR " + vx + ", " + vy, .supported = true};
        case 0x2:
            return {.mnemonic = "AND " + vx + ", " + vy, .supported = true};
        case 0x3:
            return {.mnemonic = "XOR " + vx + ", " + vy, .supported = true};
        case 0x4:
            return {.mnemonic = "ADD " + vx + ", " + vy, .supported = true};
        case 0x5:
            return {.mnemonic = "SUB " + vx + ", " + vy, .supported = true};
        case 0x6:
            return {.mnemonic = quirks.shift_uses_vy ? "SHR " + vx + ", " + vy : "SHR " + vx,
                    .supported = true};
        case 0x7:
            return {.mnemonic = "SUBN " + vx + ", " + vy, .supported = true};
        case 0xE:
            return {.mnemonic = quirks.shift_uses_vy ? "SHL " + vx + ", " + vy : "SHL " + vx,
                    .supported = true};
        default:
            return unsupported(opcode);
        }
    case 0x9:
        return n == 0U
                   ? InstructionDescription{.mnemonic = "SNE " + vx + ", " + vy, .supported = true}
                   : unsupported(opcode);
    case 0xA:
        return {.mnemonic = "LD I, " + hex_value(address, 3), .supported = true};
    case 0xB:
        return {.mnemonic = "JP " + register_name(quirks.jump_uses_vx ? x : 0U) + ", " +
                            hex_value(address, 3),
                .supported = true};
    case 0xC:
        return {.mnemonic = "RND " + vx + ", " + hex_value(byte, 2), .supported = true};
    case 0xD:
        return {.mnemonic = "DRW " + vx + ", " + vy + ", " + hex_value(n, 1) +
                            (quirks.sprites_wrap ? " ; wrap" : " ; clip"),
                .supported = true};
    case 0xE:
        if (byte == 0x9EU) {
            return {.mnemonic = "SKP " + vx, .supported = true};
        }
        if (byte == 0xA1U) {
            return {.mnemonic = "SKNP " + vx, .supported = true};
        }
        return unsupported(opcode);
    case 0xF:
        switch (byte) {
        case 0x07:
            return {.mnemonic = "LD " + vx + ", DT", .supported = true};
        case 0x0A:
            return {.mnemonic = "LD " + vx + ", K", .supported = true};
        case 0x15:
            return {.mnemonic = "LD DT, " + vx, .supported = true};
        case 0x18:
            return {.mnemonic = "LD ST, " + vx, .supported = true};
        case 0x1E:
            return {.mnemonic = "ADD I, " + vx, .supported = true};
        case 0x29:
            return {.mnemonic = "LD F, " + vx, .supported = true};
        case 0x33:
            return {.mnemonic = "LD B, " + vx, .supported = true};
        case 0x55:
            return {.mnemonic =
                        "LD [I], " + vx +
                        (quirks.load_store_increment_i ? " ; increment I" : " ; preserve I"),
                    .supported = true};
        case 0x65:
            return {.mnemonic =
                        "LD " + vx + ", [I]" +
                        (quirks.load_store_increment_i ? " ; increment I" : " ; preserve I"),
                    .supported = true};
        default:
            return unsupported(opcode);
        }
    default:
        return unsupported(opcode);
    }
}

std::vector<DisassemblyLine> disassemble_rom(const std::span<const std::uint8_t> rom,
                                             const ProfileName profile,
                                             const std::uint16_t origin) {
    const auto available = static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max()) -
                           static_cast<std::size_t>(origin) + 1U;
    if (rom.size() > available) {
        throw std::invalid_argument("ROM disassembly range exceeds 16-bit address space");
    }

    std::vector<DisassemblyLine> lines;
    lines.reserve((rom.size() + 1U) / 2U);
    for (std::size_t offset = 0U; offset < rom.size(); offset += 2U) {
        const auto address = static_cast<std::uint16_t>(static_cast<std::size_t>(origin) + offset);
        if (offset + 1U == rom.size()) {
            lines.push_back({.address = address,
                             .bytes = {rom[offset], 0U},
                             .byte_count = 1U,
                             .mnemonic = ".byte " + hex_value(rom[offset], 2),
                             .supported = false});
            continue;
        }
        const auto opcode = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(rom[offset]) << 8U) | rom[offset + 1U]);
        auto description = describe_instruction(opcode, profile);
        lines.push_back({.address = address,
                         .bytes = {rom[offset], rom[offset + 1U]},
                         .byte_count = 2U,
                         .mnemonic = std::move(description.mnemonic),
                         .supported = description.supported});
    }
    return lines;
}

std::string format_disassembly_line(const DisassemblyLine& line) {
    std::ostringstream output;
    output << std::uppercase << std::hex << std::setw(4) << std::setfill('0') << line.address
           << "  " << std::setw(2) << static_cast<unsigned int>(line.bytes[0]);
    if (line.byte_count == 2U) {
        output << ' ' << std::setw(2) << static_cast<unsigned int>(line.bytes[1]) << "  ";
    } else {
        output << "     ";
    }
    output << line.mnemonic;
    return output.str();
}

} // namespace chip8
