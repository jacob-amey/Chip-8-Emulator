/**
 * @file rom_loader.hpp
 * @brief File-system ROM loading with actionable validation errors.
 */
#pragma once

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <vector>

namespace chip8 {

/** Raised when a ROM cannot be read or does not fit the CHIP-8 address space. */
class RomError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/** Reads a non-empty ROM no larger than the memory available at address 0x200. */
[[nodiscard]] std::vector<std::uint8_t> load_rom_file(const std::filesystem::path& path);

} // namespace chip8
