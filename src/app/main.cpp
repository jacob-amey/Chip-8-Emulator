/**
 * @file main.cpp
 * @brief Application composition root joining CLI, core, scheduler, and SDL platform.
 */
#include "app/cli.hpp"
#include "chip8/chip8.hpp"
#include "chip8/disassembler.hpp"
#include "chip8/rom_loader.hpp"
#include "chip8/scheduler.hpp"
#include "platform/sdl_platform.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <span>
#include <string>

namespace {

std::filesystem::path default_rom_path(const std::filesystem::path& executable) {
    // A macOS app bundle carries BytePong in Contents/Resources so Finder launches remain
    // self-contained. Conventional installs use the bin/share hierarchy; development builds
    // fall back to the generated path so source changes are exercised immediately.
    const auto bundle_candidate =
        (std::filesystem::absolute(executable).parent_path() / ".." / "Resources" / "bytepong.ch8")
            .lexically_normal();
    if (std::filesystem::is_regular_file(bundle_candidate)) {
        return bundle_candidate;
    }
    const auto installed_candidate = (std::filesystem::absolute(executable).parent_path() / ".." /
                                      "share" / "bytechip8" / "bytepong.ch8")
                                         .lexically_normal();
    if (std::filesystem::is_regular_file(installed_candidate)) {
        return installed_candidate;
    }
    return BYTEPONG_ROM_PATH;
}

void print_disassembly(const std::span<const std::uint8_t> rom,
                       const std::filesystem::path& rom_path, const chip8::ProfileName profile) {
    std::cout << "; ByteChip8 linear disassembly\n"
              << "; ROM: " << rom_path.string() << '\n'
              << "; Profile: " << chip8::to_string(profile) << '\n';
    for (const auto& line : chip8::disassemble_rom(rom, profile, chip8::Chip8::program_start)) {
        std::cout << chip8::format_disassembly_line(line) << '\n';
    }
}

void configure_trace(chip8::Chip8& machine, const chip8::ProfileName profile) {
    machine.set_trace_sink([profile](const chip8::TraceEntry& entry) {
        std::cerr << std::hex << std::uppercase << std::setfill('0') << "PC=" << std::setw(4)
                  << entry.pc << " OP=" << std::setw(4) << entry.opcode << " I=" << std::setw(4)
                  << entry.index << " V0=" << std::setw(2)
                  << static_cast<unsigned int>(entry.registers[0]) << " VF=" << std::setw(2)
                  << static_cast<unsigned int>(entry.registers[0xF]) << "  "
                  << chip8::describe_instruction(entry.opcode, profile).mnemonic << std::dec
                  << '\n';
    });
}

} // namespace

int main(const int argc, const char* const argv[]) {
    try {
        const auto options = chip8::app::parse_options(argc, argv);
        if (options.show_help) {
            std::cout << chip8::app::help_text();
            return 0;
        }
        if (options.show_version) {
            std::cout << chip8::app::version_text();
            return 0;
        }

        const auto rom_path =
            options.rom_path.empty() ? default_rom_path(argv[0]) : options.rom_path;
        const auto rom = chip8::load_rom_file(rom_path);
        if (options.disassemble) {
            print_disassembly(rom, rom_path, options.profile);
            return 0;
        }
        chip8::Chip8 machine(options.profile, options.random_seed);
        machine.load_rom(rom);
        if (options.trace) {
            configure_trace(machine, options.profile);
        }

        chip8::platform::SdlPlatform platform(options.display_scale);
        if (!platform.audio_available()) {
            std::cerr << "warning: SDL audio is unavailable; continuing muted\n";
        }
        chip8::Scheduler scheduler(options.cpu_frequency_hz);
        auto previous_time = std::chrono::steady_clock::now();
        bool running = true;
        bool paused = false;
        bool muted = options.mute || !platform.audio_available();
        bool automatic_capture_complete = false;
        const auto rom_name =
            options.rom_path.empty() ? std::string("BytePong") : rom_path.filename().string();

        while (running) {
            const auto commands = platform.poll_events(machine);
            running = !commands.quit;
            if (commands.toggle_pause) {
                paused = !paused;
                scheduler.reset();
            }
            if (commands.reset) {
                machine.load_rom(rom);
                scheduler.reset();
            }
            if (commands.toggle_fullscreen) {
                platform.toggle_fullscreen();
            }
            if (commands.toggle_mute) {
                muted = !muted;
            }

            const auto current_time = std::chrono::steady_clock::now();
            // Capping a delayed host frame avoids a visible catch-up burst after a debugger stop.
            const auto maximum_elapsed =
                std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                    std::chrono::milliseconds(250));
            const auto elapsed = std::min(current_time - previous_time, maximum_elapsed);
            previous_time = current_time;
            if (!paused) {
                const auto work = scheduler.advance(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed));
                for (std::size_t cycle = 0U; cycle < work.cpu_cycles; ++cycle) {
                    machine.step();
                }
                for (std::size_t tick = 0U; tick < work.timer_ticks; ++tick) {
                    machine.tick_timers();
                }
            }
            platform.set_buzzer(!paused && !muted && machine.sound_timer() > 0U);
            platform.render(machine, paused, muted, options.cpu_frequency_hz, rom_name);

            if (commands.screenshot) {
                platform.save_screenshot("bytepong-screenshot.bmp");
                std::cout << "saved bytepong-screenshot.bmp\n";
            }
            if (!options.screenshot_path.empty() && !automatic_capture_complete &&
                machine.executed_instructions() >= options.screenshot_after_cycles) {
                platform.save_screenshot(options.screenshot_path);
                automatic_capture_complete = true;
                std::cout << "saved " << options.screenshot_path.string() << '\n';
                if (options.exit_after_screenshot) {
                    running = false;
                }
            }
            chip8::platform::SdlPlatform::sleep_for(1U);
        }
        platform.set_buzzer(false);
        return 0;
    } catch (const chip8::app::CliError& error) {
        std::cerr << "bytechip8: " << error.what() << "\nTry 'bytechip8 --help' for usage.\n";
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "bytechip8: " << error.what() << '\n';
        return 1;
    }
}
