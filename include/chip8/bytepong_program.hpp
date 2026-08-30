/**
 * @file bytepong_program.hpp
 * @brief Reproducible source entry point for the original BytePong ROM.
 */
#pragma once

#include <cstdint>
#include <vector>

namespace chip8::bytepong {

/** Builds the complete BytePong ROM from typed, human-readable instructions. */
[[nodiscard]] std::vector<std::uint8_t> build_rom();

} // namespace chip8::bytepong
