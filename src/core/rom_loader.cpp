/** @file rom_loader.cpp */
#include "chip8/rom_loader.hpp"

#include "chip8/chip8.hpp"

#include <fstream>
#include <sstream>
#include <system_error>

namespace chip8 {

std::vector<std::uint8_t> load_rom_file(const std::filesystem::path& path) {
    std::error_code error;
    const auto status = std::filesystem::status(path, error);
    if (error || !std::filesystem::exists(status)) {
        throw RomError("ROM does not exist: " + path.string());
    }
    if (!std::filesystem::is_regular_file(status)) {
        throw RomError("ROM path is not a regular file: " + path.string());
    }

    const auto size = std::filesystem::file_size(path, error);
    if (error) {
        throw RomError("cannot determine ROM size: " + path.string());
    }
    if (size == 0U) {
        throw RomError("ROM is empty: " + path.string());
    }
    if (size > Chip8::max_rom_size) {
        std::ostringstream message;
        message << "ROM is " << size << " bytes; CHIP-8 allows at most " << Chip8::max_rom_size
                << " bytes at 0x200: " << path.string();
        throw RomError(message.str());
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw RomError("ROM is not readable: " + path.string());
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!input || input.gcount() != static_cast<std::streamsize>(bytes.size())) {
        throw RomError("ROM could not be read completely: " + path.string());
    }
    return bytes;
}

} // namespace chip8
