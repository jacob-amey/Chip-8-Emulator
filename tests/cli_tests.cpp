/** @file cli_tests.cpp */
#include "app/cli.hpp"
#include "chip8/compatibility.hpp"
#include "test_harness.hpp"

#include <cstdint>
#include <string>

TEST_CASE("CLI defaults select BytePong-friendly CHIP-48 behavior") {
    const char* argv[] = {"bytechip8"};
    const auto options = chip8::app::parse_options(1, argv);
    CHECK(options.rom_path.empty());
    CHECK(options.profile == chip8::ProfileName::chip48);
    CHECK(options.display_scale == 12);
    CHECK(options.cpu_frequency_hz == 700.0);
    CHECK(options.random_seed == 200U);
}

TEST_CASE("CLI parses every user-facing emulator configuration") {
    const char* argv[] = {"bytechip8",
                          "--rom",
                          "game.ch8",
                          "--profile",
                          "vip",
                          "--scale",
                          "8",
                          "--hz",
                          "900.5",
                          "--seed",
                          "42",
                          "--mute",
                          "--trace",
                          "--disassemble",
                          "--screenshot",
                          "shot.bmp",
                          "--screenshot-after",
                          "1234",
                          "--exit-after-screenshot"};
    const auto options = chip8::app::parse_options(19, argv);
    CHECK(options.rom_path == "game.ch8");
    CHECK(options.profile == chip8::ProfileName::cosmac_vip);
    CHECK(options.display_scale == 8);
    CHECK(options.cpu_frequency_hz == 900.5);
    CHECK(options.random_seed == 42U);
    CHECK(options.mute);
    CHECK(options.trace);
    CHECK(options.disassemble);
    CHECK(options.screenshot_path == "shot.bmp");
    CHECK(options.screenshot_after_cycles == 1234U);
    CHECK(options.exit_after_screenshot);
}

TEST_CASE("CLI rejects unknown missing and out-of-range values") {
    const char* unknown[] = {"bytechip8", "--wat"};
    CHECK_THROWS_AS(chip8::app::parse_options(2, unknown), chip8::app::CliError);
    const char* missing[] = {"bytechip8", "--rom"};
    CHECK_THROWS_AS(chip8::app::parse_options(2, missing), chip8::app::CliError);
    const char* scale[] = {"bytechip8", "--scale", "31"};
    CHECK_THROWS_AS(chip8::app::parse_options(3, scale), chip8::app::CliError);
    const char* profile[] = {"bytechip8", "--profile", "modern"};
    CHECK_THROWS_AS(chip8::app::parse_options(3, profile), chip8::app::CliError);
    const char* capture[] = {"bytechip8", "--exit-after-screenshot"};
    CHECK_THROWS_AS(chip8::app::parse_options(2, capture), chip8::app::CliError);
}

TEST_CASE("help text describes required options controls and BytePong mapping") {
    const auto help = chip8::app::help_text();
    CHECK(help.find("--profile") != std::string::npos);
    CHECK(help.find("--disassemble") != std::string::npos);
    CHECK(help.find("F11 fullscreen") != std::string::npos);
    CHECK(help.find("BytePong") != std::string::npos);
    CHECK(help.find("PLAYER (left) = 1/Q") != std::string::npos);
    CHECK(help.find("CPU (right) is automatic") != std::string::npos);
}

TEST_CASE("CLI version flag exposes the configured release without starting SDL") {
    const char* argv[] = {"bytechip8", "--version"};
    const auto options = chip8::app::parse_options(2, argv);
    CHECK(options.show_version);
    CHECK(chip8::app::version_text() == std::string("ByteChip8 ") + BYTECHIP8_TEST_VERSION + "\n");
}
