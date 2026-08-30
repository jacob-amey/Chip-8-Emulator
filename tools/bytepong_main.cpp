/** @file bytepong_main.cpp */
#include "chip8/bytepong_program.hpp"
#include "chip8/rom_builder.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

int main(const int argc, const char* const argv[]) {
    if (argc != 2) {
        std::cerr << "usage: bytepong_builder OUTPUT.ch8\n";
        return 2;
    }
    try {
        const auto rom = chip8::bytepong::build_rom();
        chip8::rom::write_rom_file(std::filesystem::path(argv[1]), rom);
        std::cout << "wrote " << rom.size() << " bytes to " << argv[1] << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "bytepong_builder: " << error.what() << '\n';
        return 1;
    }
}
