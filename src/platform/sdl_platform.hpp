/**
 * @file sdl_platform.hpp
 * @brief RAII SDL graphics, input, timing, screenshot, and buzzer boundary.
 */
#pragma once

#include "chip8/chip8.hpp"

#include <SDL.h>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace chip8::platform {

/** One frame's application-level commands derived from SDL events. */
struct RuntimeCommands {
    bool quit{};
    bool toggle_pause{};
    bool reset{};
    bool toggle_fullscreen{};
    bool toggle_mute{};
    bool screenshot{};
};

/** Owns every SDL resource and translates host events into CHIP-8 input. */
class SdlPlatform {
public:
    /** Creates a resizable nearest-neighbor window and best-effort audio output. */
    explicit SdlPlatform(int display_scale);
    ~SdlPlatform();

    SdlPlatform(const SdlPlatform&) = delete;
    SdlPlatform& operator=(const SdlPlatform&) = delete;
    SdlPlatform(SdlPlatform&&) = delete;
    SdlPlatform& operator=(SdlPlatform&&) = delete;

    /** Pumps all pending events and updates the supplied virtual keypad. */
    [[nodiscard]] RuntimeCommands poll_events(Chip8& machine);

    /** Renders the 64x32 framebuffer and updates non-obscuring title status. */
    void render(const Chip8& machine, bool paused, bool muted, double cpu_frequency_hz,
                const std::string& rom_name);

    /** Enables the square-wave callback only while the VM sound timer is nonzero. */
    void set_buzzer(bool enabled) noexcept;

    /** Toggles desktop fullscreen without changing the logical 64x32 canvas. */
    void toggle_fullscreen();

    /** Captures the actual current renderer output to an SDL BMP file. */
    void save_screenshot(const std::filesystem::path& path) const;

    /** Sleeps briefly when a software renderer is not synchronized to display refresh. */
    static void sleep_for(std::uint32_t milliseconds) noexcept;

    [[nodiscard]] bool audio_available() const noexcept {
        return audio_device_ != 0U;
    }

private:
    struct AudioState {
        std::atomic<bool> enabled{false};
        double phase{};
        int sample_rate{48'000};
    };

    struct WindowDeleter {
        void operator()(SDL_Window* window) const noexcept;
    };
    struct RendererDeleter {
        void operator()(SDL_Renderer* renderer) const noexcept;
    };

    static void audio_callback(void* user_data, Uint8* stream, int length) noexcept;
    static void release_all_keys(Chip8& machine);

    std::unique_ptr<SDL_Window, WindowDeleter> window_;
    std::unique_ptr<SDL_Renderer, RendererDeleter> renderer_;
    SDL_AudioDeviceID audio_device_{};
    AudioState audio_state_{};
    bool fullscreen_{};
    std::string last_title_;
};

} // namespace chip8::platform
