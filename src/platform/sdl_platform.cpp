/** @file sdl_platform.cpp */
#include "platform/sdl_platform.hpp"

#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace chip8::platform {
namespace {

[[nodiscard]] std::runtime_error sdl_error(const std::string& operation) {
    return std::runtime_error(operation + ": " + SDL_GetError());
}

[[nodiscard]] std::optional<std::uint8_t> map_key(const SDL_Keycode key) {
    switch (key) {
    case SDLK_1:
        return 0x1U;
    case SDLK_2:
        return 0x2U;
    case SDLK_3:
        return 0x3U;
    case SDLK_4:
        return 0xCU;
    case SDLK_q:
        return 0x4U;
    case SDLK_w:
        return 0x5U;
    case SDLK_e:
        return 0x6U;
    case SDLK_r:
        return 0xDU;
    case SDLK_a:
        return 0x7U;
    case SDLK_s:
        return 0x8U;
    case SDLK_d:
        return 0x9U;
    case SDLK_f:
        return 0xEU;
    case SDLK_z:
        return 0xAU;
    case SDLK_x:
        return 0x0U;
    case SDLK_c:
        return 0xBU;
    case SDLK_v:
        return 0xFU;
    default:
        return std::nullopt;
    }
}

} // namespace

void SdlPlatform::WindowDeleter::operator()(SDL_Window* const window) const noexcept {
    SDL_DestroyWindow(window);
}

void SdlPlatform::RendererDeleter::operator()(SDL_Renderer* const renderer) const noexcept {
    SDL_DestroyRenderer(renderer);
}

SdlPlatform::SdlPlatform(const int display_scale) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
        throw sdl_error("SDL initialization failed");
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    const auto width = static_cast<int>(Chip8::display_width) * display_scale;
    const auto height = static_cast<int>(Chip8::display_height) * display_scale;
    window_.reset(SDL_CreateWindow("ByteChip8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI));
    if (!window_) {
        SDL_Quit();
        throw sdl_error("window creation failed");
    }
    SDL_SetWindowMinimumSize(window_.get(), static_cast<int>(Chip8::display_width) * 2,
                             static_cast<int>(Chip8::display_height) * 2);

    renderer_.reset(SDL_CreateRenderer(
        window_.get(), -1,
        static_cast<Uint32>(SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC)));
    if (!renderer_) {
        renderer_.reset(SDL_CreateRenderer(window_.get(), -1, SDL_RENDERER_SOFTWARE));
    }
    if (!renderer_) {
        window_.reset();
        SDL_Quit();
        throw sdl_error("renderer creation failed");
    }
    if (SDL_RenderSetLogicalSize(renderer_.get(), static_cast<int>(Chip8::display_width),
                                 static_cast<int>(Chip8::display_height)) != 0 ||
        SDL_RenderSetIntegerScale(renderer_.get(), SDL_TRUE) != 0) {
        renderer_.reset();
        window_.reset();
        SDL_Quit();
        throw sdl_error("integer renderer setup failed");
    }

    SDL_AudioSpec desired{};
    desired.freq = audio_state_.sample_rate;
    desired.format = AUDIO_S16SYS;
    desired.channels = 1U;
    desired.samples = 512U;
    desired.callback = &SdlPlatform::audio_callback;
    desired.userdata = &audio_state_;
    SDL_AudioSpec obtained{};
    audio_device_ = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
    if (audio_device_ != 0U) {
        audio_state_.sample_rate = obtained.freq;
        SDL_PauseAudioDevice(audio_device_, 0);
    }
}

SdlPlatform::~SdlPlatform() {
    if (audio_device_ != 0U) {
        SDL_CloseAudioDevice(audio_device_);
    }
    renderer_.reset();
    window_.reset();
    SDL_Quit();
}

void SdlPlatform::audio_callback(void* const user_data, Uint8* const stream,
                                 const int length) noexcept {
    auto& state = *static_cast<AudioState*>(user_data);
    std::memset(stream, 0, static_cast<std::size_t>(length));
    if (!state.enabled.load(std::memory_order_relaxed)) {
        return;
    }

    auto* samples = reinterpret_cast<Sint16*>(stream);
    const auto sample_count = length / static_cast<int>(sizeof(Sint16));
    constexpr double frequency = 440.0;
    const auto phase_step = frequency / static_cast<double>(state.sample_rate);
    for (int index = 0; index < sample_count; ++index) {
        samples[index] =
            state.phase < 0.5 ? static_cast<Sint16>(5'000) : static_cast<Sint16>(-5'000);
        state.phase += phase_step;
        if (state.phase >= 1.0) {
            state.phase -= 1.0;
        }
    }
}

void SdlPlatform::release_all_keys(Chip8& machine) {
    for (std::uint8_t key = 0U; key < 16U; ++key) {
        machine.set_key(key, false);
    }
}

RuntimeCommands SdlPlatform::poll_events(Chip8& machine) {
    RuntimeCommands commands;
    SDL_Event event{};
    while (SDL_PollEvent(&event) != 0) {
        if (event.type == SDL_QUIT) {
            commands.quit = true;
        } else if (event.type == SDL_WINDOWEVENT &&
                   event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            // A released key can be missed after focus changes; clearing avoids stuck paddles.
            release_all_keys(machine);
        } else if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
            const auto pressed = event.type == SDL_KEYDOWN;
            if (const auto key = map_key(event.key.keysym.sym)) {
                machine.set_key(*key, pressed);
            }
            if (!pressed || event.key.repeat != 0U) {
                continue;
            }
            switch (event.key.keysym.sym) {
            case SDLK_ESCAPE:
                commands.quit = true;
                break;
            case SDLK_SPACE:
                commands.toggle_pause = true;
                break;
            case SDLK_F2:
                commands.reset = true;
                break;
            case SDLK_F11:
                commands.toggle_fullscreen = true;
                break;
            case SDLK_m:
                commands.toggle_mute = true;
                break;
            case SDLK_F12:
                commands.screenshot = true;
                break;
            default:
                break;
            }
        }
    }
    return commands;
}

void SdlPlatform::render(const Chip8& machine, const bool paused, const bool muted,
                         const double cpu_frequency_hz, const std::string& rom_name) {
    SDL_SetRenderDrawColor(renderer_.get(), 10U, 13U, 20U, 255U);
    SDL_RenderClear(renderer_.get());
    SDL_SetRenderDrawColor(renderer_.get(), 100U, 238U, 174U, 255U);

    std::vector<SDL_Point> points;
    points.reserve(Chip8::display_size);
    for (std::size_t y = 0U; y < Chip8::display_height; ++y) {
        for (std::size_t x = 0U; x < Chip8::display_width; ++x) {
            if (machine.display()[y * Chip8::display_width + x] != 0U) {
                points.push_back({.x = static_cast<int>(x), .y = static_cast<int>(y)});
            }
        }
    }
    if (!points.empty()) {
        SDL_RenderDrawPoints(renderer_.get(), points.data(), static_cast<int>(points.size()));
    }
    SDL_RenderPresent(renderer_.get());

    std::ostringstream title;
    title << "ByteChip8 - " << rom_name << " | " << (paused ? "PAUSED" : "RUNNING") << " | "
          << static_cast<int>(std::lround(cpu_frequency_hz)) << " Hz | "
          << (muted || !audio_available() ? "MUTED" : "AUDIO");
    if (title.str() != last_title_) {
        last_title_ = title.str();
        SDL_SetWindowTitle(window_.get(), last_title_.c_str());
    }
}

void SdlPlatform::set_buzzer(const bool enabled) noexcept {
    audio_state_.enabled.store(enabled, std::memory_order_relaxed);
}

void SdlPlatform::toggle_fullscreen() {
    const auto flags = fullscreen_ ? 0U : static_cast<Uint32>(SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (SDL_SetWindowFullscreen(window_.get(), flags) != 0) {
        throw sdl_error("fullscreen toggle failed");
    }
    fullscreen_ = !fullscreen_;
}

void SdlPlatform::save_screenshot(const std::filesystem::path& path) const {
    int width = 0;
    int height = 0;
    if (SDL_GetRendererOutputSize(renderer_.get(), &width, &height) != 0) {
        throw sdl_error("cannot query screenshot dimensions");
    }
    using SurfacePointer = std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)>;
    SurfacePointer surface(
        SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32),
        &SDL_FreeSurface);
    if (!surface) {
        throw sdl_error("cannot allocate screenshot surface");
    }
    if (SDL_RenderReadPixels(renderer_.get(), nullptr, SDL_PIXELFORMAT_RGBA32, surface->pixels,
                             surface->pitch) != 0) {
        throw sdl_error("cannot read renderer pixels");
    }
    if (SDL_SaveBMP(surface.get(), path.string().c_str()) != 0) {
        throw sdl_error("cannot save screenshot to " + path.string());
    }
}

void SdlPlatform::sleep_for(const std::uint32_t milliseconds) noexcept {
    SDL_Delay(milliseconds);
}

} // namespace chip8::platform
