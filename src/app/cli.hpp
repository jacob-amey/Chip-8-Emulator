/**
 * @file cli.hpp
 * @brief Command-line configuration independent of SDL startup.
 */
#pragma once

#include "chip8/compatibility.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace chip8::app {

/** Fully validated process options. */
struct Options {
    std::filesystem::path rom_path;
    ProfileName profile{ProfileName::chip48};
    int display_scale{12};
    double cpu_frequency_hz{700.0};
    std::uint32_t random_seed{0xC8U};
    bool mute{};
    bool trace{};
    bool disassemble{};
    bool show_help{};
    bool show_version{};
    std::filesystem::path screenshot_path;
    std::size_t screenshot_after_cycles{8'000U};
    bool exit_after_screenshot{};
};

/** Raised for invalid user input; main presents the message with a help hint. */
class CliError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/** Parses command-line arguments without touching SDL or the filesystem. */
[[nodiscard]] Options parse_options(int argc, const char* const argv[]);

/** Returns complete, stable help text. */
[[nodiscard]] std::string help_text();

/** Returns the release identity compiled from the CMake project version. */
[[nodiscard]] std::string version_text();

} // namespace chip8::app
