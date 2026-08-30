/** @file rom_builder.cpp */
#include "chip8/rom_builder.hpp"

#include <fstream>
#include <limits>
#include <stdexcept>

namespace chip8::rom {

void RomBuilder::label(std::string name) {
    if (name.empty()) {
        throw std::invalid_argument("ROM label cannot be empty");
    }
    if (!labels_.emplace(std::move(name), current_address()).second) {
        throw std::invalid_argument("duplicate ROM label");
    }
}

void RomBuilder::instruction(const std::uint16_t opcode) {
    bytes_.push_back(static_cast<std::uint8_t>(opcode >> 8U));
    bytes_.push_back(static_cast<std::uint8_t>(opcode & 0x00FFU));
}

void RomBuilder::address_instruction(const std::uint16_t opcode_prefix, std::string label_name) {
    if ((opcode_prefix & 0x0FFFU) != 0U) {
        throw std::invalid_argument("address instruction prefix must reserve its low 12 bits");
    }
    const auto offset = bytes_.size();
    instruction(opcode_prefix);
    fixups_.push_back({.offset = offset, .label = std::move(label_name), .prefix = opcode_prefix});
}

void RomBuilder::data(const std::span<const std::uint8_t> bytes) {
    bytes_.insert(bytes_.end(), bytes.begin(), bytes.end());
}

std::uint16_t RomBuilder::current_address() const {
    const auto address = static_cast<std::size_t>(origin) + bytes_.size();
    if (address > 0x0FFFU) {
        throw std::length_error("ROM builder exceeded CHIP-8 memory");
    }
    return static_cast<std::uint16_t>(address);
}

std::vector<std::uint8_t> RomBuilder::finish() const {
    auto output = bytes_;
    for (const auto& fixup : fixups_) {
        const auto label = labels_.find(fixup.label);
        if (label == labels_.end()) {
            throw std::logic_error("unresolved ROM label: " + fixup.label);
        }
        const auto opcode = static_cast<std::uint16_t>(fixup.prefix | label->second);
        output.at(fixup.offset) = static_cast<std::uint8_t>(opcode >> 8U);
        output.at(fixup.offset + 1U) = static_cast<std::uint8_t>(opcode & 0x00FFU);
    }
    return output;
}

void write_rom_file(const std::filesystem::path& path, const std::span<const std::uint8_t> bytes) {
    if (bytes.empty()) {
        throw std::invalid_argument("refusing to write an empty ROM");
    }
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("cannot open ROM output: " + path.string());
    }
    output.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    if (!output) {
        throw std::runtime_error("failed while writing ROM output: " + path.string());
    }
}

} // namespace chip8::rom
