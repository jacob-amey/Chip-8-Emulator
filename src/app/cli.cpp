/** @file cli.cpp */
#include "app/cli.hpp"

#include "chip8/compatibility.hpp"

#include <charconv>
#include <cmath>
#include <limits>
#include <string_view>

namespace chip8::app {
namespace {

std::string_view require_value(const int argc, const char* const argv[], int& index,
                               const std::string_view option) {
    if (index + 1 >= argc) {
        throw CliError(std::string(option) + " requires a value");
    }
    ++index;
    return argv[index];
}

template <typename Integer>
Integer parse_integer(const std::string_view text, const std::string_view option) {
    Integer value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) {
        throw CliError(std::string(option) + " expects a decimal integer, got '" +
                       std::string(text) + "'");
    }
    return value;
}

double parse_frequency(const std::string_view text) {
    double value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || !std::isfinite(value) ||
        value < 60.0 || value > 5'000.0) {
        throw CliError("--hz expects a value from 60 through 5000, got '" + std::string(text) +
                       "'");
    }
    return value;
}

} // namespace

Options parse_options(const int argc, const char* const argv[]) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--help" || argument == "-h") {
            options.show_help = true;
        } else if (argument == "--version" || argument == "-V") {
            options.show_version = true;
        } else if (argument == "--rom") {
            options.rom_path = require_value(argc, argv, index, argument);
        } else if (argument == "--profile") {
            const auto value = require_value(argc, argv, index, argument);
            try {
                options.profile = parse_profile(value);
            } catch (const std::invalid_argument& error) {
                throw CliError(error.what());
            }
        } else if (argument == "--scale") {
            const auto value =
                parse_integer<int>(require_value(argc, argv, index, argument), argument);
            if (value < 2 || value > 30) {
                throw CliError("--scale expects an integer from 2 through 30");
            }
            options.display_scale = value;
        } else if (argument == "--hz") {
            options.cpu_frequency_hz = parse_frequency(require_value(argc, argv, index, argument));
        } else if (argument == "--seed") {
            options.random_seed =
                parse_integer<std::uint32_t>(require_value(argc, argv, index, argument), argument);
        } else if (argument == "--mute") {
            options.mute = true;
        } else if (argument == "--trace") {
            options.trace = true;
        } else if (argument == "--disassemble") {
            options.disassemble = true;
        } else if (argument == "--screenshot") {
            options.screenshot_path = require_value(argc, argv, index, argument);
        } else if (argument == "--screenshot-after") {
            const auto value =
                parse_integer<std::size_t>(require_value(argc, argv, index, argument), argument);
            if (value == 0U) {
                throw CliError("--screenshot-after must be greater than zero");
            }
            options.screenshot_after_cycles = value;
        } else if (argument == "--exit-after-screenshot") {
            options.exit_after_screenshot = true;
        } else if (!argument.empty() && argument.front() == '-') {
            throw CliError("unknown option '" + std::string(argument) + "'");
        } else if (options.rom_path.empty()) {
            // A positional ROM remains convenient while --rom keeps scripts explicit.
            options.rom_path = argument;
        } else {
            throw CliError("multiple ROM paths supplied");
        }
    }
    if (options.exit_after_screenshot && options.screenshot_path.empty()) {
        throw CliError("--exit-after-screenshot requires --screenshot PATH");
    }
    return options;
}

std::string help_text() {
    return R"(ByteChip8 - a crisp, deterministic CHIP-8 emulator

Usage:
  bytechip8 [ROM] [options]
  bytechip8 --rom PATH [options]

With no ROM, the bundled player-versus-CPU BytePong game starts automatically.

Options:
  --rom PATH                CHIP-8 ROM to load
  --profile vip|chip48      Interpreter quirks (default: chip48)
  --scale N                 Initial integer display scale, 2..30 (default: 12)
  --hz RATE                 CPU instruction rate, 60..5000 (default: 700)
  --seed N                  Decimal PRNG seed (default: 200)
  --mute                    Start with buzzer audio muted
  --trace                   Print state and mnemonic before every instruction
  --disassemble             Print a profile-aware ROM listing and exit without SDL
  --screenshot PATH         Save an actual SDL renderer capture as BMP
  --screenshot-after N      Capture after N executed cycles (default: 8000)
  --exit-after-screenshot   Exit immediately after a requested capture
  -V, --version             Show the ByteChip8 release version
  -h, --help                Show this help

Runtime controls:
  1 2 3 4 / Q W E R / A S D F / Z X C V   CHIP-8 hexadecimal keypad
  Space pause/resume   F2 reset   F11 fullscreen   M mute   F12 screenshot   Esc quit

BytePong: player paddle = 1/Q, CPU controls the right paddle, X = reset match.
)";
}

std::string version_text() {
    return "ByteChip8 " BYTECHIP8_VERSION "\n";
}

} // namespace chip8::app
