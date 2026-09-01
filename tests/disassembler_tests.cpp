/** @file disassembler_tests.cpp */
#include "chip8/chip8.hpp"
#include "chip8/disassembler.hpp"
#include "test_harness.hpp"

#include <array>
#include <cstdint>
#include <iomanip>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

struct ExpectedInstruction {
    std::uint16_t opcode;
    std::string_view mnemonic;
};

} // namespace

TEST_CASE("disassembler names every standard opcode family") {
    constexpr std::array cases{
        ExpectedInstruction{0x0123U, "SYS 0x123"},
        ExpectedInstruction{0x00E0U, "CLS"},
        ExpectedInstruction{0x00EEU, "RET"},
        ExpectedInstruction{0x1234U, "JP 0x234"},
        ExpectedInstruction{0x2234U, "CALL 0x234"},
        ExpectedInstruction{0x31ABU, "SE V1, 0xAB"},
        ExpectedInstruction{0x41ABU, "SNE V1, 0xAB"},
        ExpectedInstruction{0x5120U, "SE V1, V2"},
        ExpectedInstruction{0x61ABU, "LD V1, 0xAB"},
        ExpectedInstruction{0x71ABU, "ADD V1, 0xAB"},
        ExpectedInstruction{0x8120U, "LD V1, V2"},
        ExpectedInstruction{0x8121U, "OR V1, V2"},
        ExpectedInstruction{0x8122U, "AND V1, V2"},
        ExpectedInstruction{0x8123U, "XOR V1, V2"},
        ExpectedInstruction{0x8124U, "ADD V1, V2"},
        ExpectedInstruction{0x8125U, "SUB V1, V2"},
        ExpectedInstruction{0x8126U, "SHR V1"},
        ExpectedInstruction{0x8127U, "SUBN V1, V2"},
        ExpectedInstruction{0x812EU, "SHL V1"},
        ExpectedInstruction{0x9120U, "SNE V1, V2"},
        ExpectedInstruction{0xA234U, "LD I, 0x234"},
        ExpectedInstruction{0xB234U, "JP V2, 0x234"},
        ExpectedInstruction{0xC1ABU, "RND V1, 0xAB"},
        ExpectedInstruction{0xD125U, "DRW V1, V2, 0x5 ; clip"},
        ExpectedInstruction{0xE19EU, "SKP V1"},
        ExpectedInstruction{0xE1A1U, "SKNP V1"},
        ExpectedInstruction{0xF107U, "LD V1, DT"},
        ExpectedInstruction{0xF10AU, "LD V1, K"},
        ExpectedInstruction{0xF115U, "LD DT, V1"},
        ExpectedInstruction{0xF118U, "LD ST, V1"},
        ExpectedInstruction{0xF11EU, "ADD I, V1"},
        ExpectedInstruction{0xF129U, "LD F, V1"},
        ExpectedInstruction{0xF133U, "LD B, V1"},
        ExpectedInstruction{0xF155U, "LD [I], V1 ; preserve I"},
        ExpectedInstruction{0xF165U, "LD V1, [I] ; preserve I"},
    };

    for (const auto& expected : cases) {
        const auto description = chip8::describe_instruction(expected.opcode);
        CHECK(description.supported);
        CHECK(description.mnemonic == expected.mnemonic);
    }
}

TEST_CASE("disassembler exposes compatibility-profile operands and edge behavior") {
    using chip8::ProfileName;
    CHECK(chip8::describe_instruction(0x8126U, ProfileName::cosmac_vip).mnemonic == "SHR V1, V2");
    CHECK(chip8::describe_instruction(0x812EU, ProfileName::cosmac_vip).mnemonic == "SHL V1, V2");
    CHECK(chip8::describe_instruction(0xB234U, ProfileName::cosmac_vip).mnemonic == "JP V0, 0x234");
    CHECK(chip8::describe_instruction(0xD125U, ProfileName::cosmac_vip).mnemonic ==
          "DRW V1, V2, 0x5 ; wrap");
    CHECK(chip8::describe_instruction(0xF155U, ProfileName::cosmac_vip).mnemonic ==
          "LD [I], V1 ; increment I");
    CHECK(chip8::describe_instruction(0xF165U, ProfileName::cosmac_vip).mnemonic ==
          "LD V1, [I] ; increment I");
}

TEST_CASE("linear disassembly preserves addresses unsupported words and trailing bytes") {
    constexpr std::array<std::uint8_t, 5> rom{0x00U, 0xE0U, 0x81U, 0x28U, 0xABU};
    const auto lines = chip8::disassemble_rom(rom);
    CHECK(lines.size() == 3U);
    CHECK(chip8::format_disassembly_line(lines[0]) == "0200  00 E0  CLS");
    CHECK(lines[1].address == 0x0202U);
    CHECK(!lines[1].supported);
    CHECK(lines[1].mnemonic == ".word 0x8128 ; unsupported");
    CHECK(chip8::format_disassembly_line(lines[2]) == "0204  AB     .byte 0xAB");

    constexpr std::array<std::uint8_t, 2> overflowing{0x00U, 0xE0U};
    CHECK_THROWS_AS(chip8::disassemble_rom(overflowing, chip8::ProfileName::chip48, 0xFFFFU),
                    std::invalid_argument);
}

TEST_CASE("disassembler support classification matches execution for every opcode encoding") {
    chip8::Chip8 machine;
    std::array<std::uint8_t, 2> rom{};
    for (std::uint32_t value = 0U; value <= 0xFFFFU; ++value) {
        const auto opcode = static_cast<std::uint16_t>(value);
        rom[0] = static_cast<std::uint8_t>(opcode >> 8U);
        rom[1] = static_cast<std::uint8_t>(opcode & 0x00FFU);
        machine.load_rom(rom);

        bool execution_recognized = true;
        try {
            machine.step();
        } catch (const chip8::ExecutionError& error) {
            execution_recognized =
                !std::string_view(error.what()).starts_with("unsupported opcode");
        }
        const auto description = chip8::describe_instruction(opcode);
        if (description.mnemonic.empty() || description.supported != execution_recognized) {
            std::ostringstream message;
            message << "disassembler disagrees with execution for opcode 0x" << std::uppercase
                    << std::hex << std::setw(4) << std::setfill('0') << opcode;
            throw test::Failure(message.str());
        }
    }
}
