/**
 * @file rom_builder.hpp
 * @brief Small typed ROM construction helper used exclusively by BytePong.
 */
#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace chip8::rom {

/**
 * Emits big-endian CHIP-8 instructions, data, and forward label fixups.
 * It intentionally implements only the facilities BytePong needs rather than a
 * second, general-purpose language and parser.
 */
class RomBuilder {
public:
    static constexpr std::uint16_t origin = 0x200;

    /** Defines a unique label at the current output address. */
    void label(std::string name);

    /** Appends one already-encoded CHIP-8 instruction. */
    void instruction(std::uint16_t opcode);

    /** Emits an address-bearing instruction and resolves `label_name` in finish(). */
    void address_instruction(std::uint16_t opcode_prefix, std::string label_name);

    /** Appends sprite or lookup data verbatim. */
    void data(std::span<const std::uint8_t> bytes);

    /** Resolves all references and returns the finished ROM. */
    [[nodiscard]] std::vector<std::uint8_t> finish() const;

    [[nodiscard]] std::uint16_t current_address() const;

private:
    struct Fixup {
        std::size_t offset{};
        std::string label;
        std::uint16_t prefix{};
    };

    std::vector<std::uint8_t> bytes_;
    std::unordered_map<std::string, std::uint16_t> labels_;
    std::vector<Fixup> fixups_;
};

/** Writes bytes atomically enough for build generation and reports I/O failures. */
void write_rom_file(const std::filesystem::path& path, std::span<const std::uint8_t> bytes);

} // namespace chip8::rom
