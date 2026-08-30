/** @file sdl_platform_tests.cpp */
#include "chip8/chip8.hpp"
#include "platform/sdl_platform.hpp"
#include "test_harness.hpp"

#include <SDL.h>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace {

void push_key(const Uint32 type, const SDL_Keycode key) {
    SDL_Event event{};
    event.type = type;
    event.key.type = type;
    event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.key.keysym.sym = key;
    event.key.repeat = 0U;
    CHECK(SDL_PushEvent(&event) == 1);
}

} // namespace

TEST_CASE("SDL runtime keys become non-conflicting application commands") {
    chip8::platform::SdlPlatform platform(2);
    chip8::Chip8 machine;
    const std::vector<std::uint8_t> rom{0x00U, 0xE0U};
    machine.load_rom(rom);
    push_key(SDL_KEYDOWN, SDLK_SPACE);
    push_key(SDL_KEYDOWN, SDLK_F2);
    push_key(SDL_KEYDOWN, SDLK_F11);
    push_key(SDL_KEYDOWN, SDLK_m);
    push_key(SDL_KEYDOWN, SDLK_F12);
    push_key(SDL_KEYDOWN, SDLK_ESCAPE);
    const auto commands = platform.poll_events(machine);
    CHECK(commands.toggle_pause);
    CHECK(commands.reset);
    CHECK(commands.toggle_fullscreen);
    CHECK(commands.toggle_mute);
    CHECK(commands.screenshot);
    CHECK(commands.quit);
}

TEST_CASE("SDL host keypad mapping drives CHIP-8 key instructions") {
    chip8::platform::SdlPlatform platform(2);
    chip8::Chip8 machine;
    const std::vector<std::uint8_t> rom{0x60U, 0x04U, 0xE0U, 0x9EU, 0x61U, 0x01U, 0x61U, 0x02U};
    machine.load_rom(rom);
    push_key(SDL_KEYDOWN, SDLK_q); // Physical Q maps to hexadecimal key 4.
    static_cast<void>(platform.poll_events(machine));
    machine.step();
    machine.step();
    CHECK(machine.pc() == 0x206U);
    machine.step();
    CHECK(machine.registers()[1] == 2U);
    push_key(SDL_KEYUP, SDLK_q);
    static_cast<void>(platform.poll_events(machine));
}

TEST_CASE("SDL renderer produces a non-empty authentic BMP capture") {
    chip8::platform::SdlPlatform platform(2);
    chip8::Chip8 machine;
    const std::vector<std::uint8_t> rom{0x60U, 0x00U, 0x61U, 0x00U, 0xA2U, 0x08U,
                                        0xD0U, 0x11U, 0x12U, 0x00U, 0xF0U};
    machine.load_rom(rom);
    for (int step = 0; step < 4; ++step) {
        machine.step();
    }
    platform.render(machine, false, true, 700.0, "renderer-test");

    const auto screenshot = std::filesystem::current_path() / "sdl-platform-test.bmp";
    std::filesystem::remove(screenshot);
    platform.save_screenshot(screenshot);
    CHECK(std::filesystem::is_regular_file(screenshot));
    CHECK(std::filesystem::file_size(screenshot) > 1'000U);
    std::filesystem::remove(screenshot);
}
