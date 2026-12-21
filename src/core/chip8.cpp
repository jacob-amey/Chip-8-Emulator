/**
 * @file chip8.cpp
 * @brief Fetch/decode/execute implementation for the complete standard instruction set.
 */
#include "chip8/chip8.hpp"

#include <algorithm>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string_view>

namespace chip8 {
namespace {

// The canonical 4x5 hexadecimal font is stored away from the ROM region, as on
// common interpreters. FX29 depends on the stable five-byte glyph stride.
constexpr std::array<std::uint8_t, 80> font_data{
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

[[nodiscard]] std::string hexadecimal(const std::uint16_t value) {
    std::ostringstream output;
    output << "0x" << std::uppercase << std::hex << std::setw(4) << std::setfill('0') << value;
    return output.str();
}

} // namespace

Chip8::Chip8(const ProfileName profile, const std::uint32_t seed)
    : profile_(profile), quirks_(quirks_for(profile)), seed_(seed), random_engine_(seed) {
    reset();
}

void Chip8::reset() {
    memory_.fill(0U);
    registers_.fill(0U);
    stack_.fill(0U);
    display_.fill(0U);
    keys_.fill(false);
    std::copy(font_data.begin(), font_data.end(), memory_.begin() + font_start);
    index_ = 0U;
    pc_ = program_start;
    stack_pointer_ = 0U;
    delay_timer_ = 0U;
    sound_timer_ = 0U;
    waiting_for_key_ = false;
    executed_instructions_ = 0U;
    random_engine_.seed(seed_);
}

void Chip8::load_rom(const std::span<const std::uint8_t> rom) {
    if (rom.empty()) {
        throw ExecutionError("cannot load an empty ROM");
    }
    if (rom.size() > max_rom_size) {
        throw ExecutionError("ROM exceeds the " + std::to_string(max_rom_size) +
                             " bytes available at address 0x0200");
    }
    reset();
    std::copy(rom.begin(), rom.end(), memory_.begin() + program_start);
}

std::uint16_t Chip8::fetch_opcode() const {
    if (pc_ > memory_size - 2U) {
        throw ExecutionError("program counter cannot fetch a complete opcode at " +
                             hexadecimal(pc_));
    }
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(memory_[pc_]) << 8U) |
                                      memory_[static_cast<std::size_t>(pc_) + 1U]);
}

void Chip8::step() {
    const auto opcode = fetch_opcode();
    if (trace_sink_) {
        trace_sink_({.pc = pc_, .opcode = opcode, .index = index_, .registers = registers_});
    }

    // Advancing before execution makes CALL push the address of the following
    // instruction. FX0A explicitly rewinds when no key is available.
    pc_ = static_cast<std::uint16_t>(pc_ + 2U);
    execute(opcode);
    ++executed_instructions_;
}

void Chip8::tick_timers() noexcept {
    if (delay_timer_ > 0U) {
        --delay_timer_;
    }
    if (sound_timer_ > 0U) {
        --sound_timer_;
    }
}

void Chip8::set_key(const std::uint8_t key, const bool pressed) {
    if (key >= keys_.size()) {
        throw std::out_of_range("CHIP-8 key must be in the range 0x0..0xF");
    }
    keys_[key] = pressed;
}

void Chip8::set_random_byte_source(RandomByteSource source) {
    random_source_ = std::move(source);
}

void Chip8::set_trace_sink(TraceSink sink) {
    trace_sink_ = std::move(sink);
}

std::uint8_t Chip8::random_byte() {
    if (random_source_) {
        return random_source_();
    }
    return static_cast<std::uint8_t>(byte_distribution_(random_engine_));
}

void Chip8::require_memory_range(const std::uint16_t start, const std::size_t length,
                                 const std::string_view operation) const {
    const auto first = static_cast<std::size_t>(start);
    if (first > memory_.size() || length > memory_.size() - first) {
        throw ExecutionError(std::string(operation) + " exceeds memory at " + hexadecimal(start));
    }
}

void Chip8::draw_sprite(const std::uint8_t x_register, const std::uint8_t y_register,
                        const std::uint8_t height) {
    require_memory_range(index_, height, "sprite read");
    registers_[0xFU] = 0U;

    const auto origin_x = static_cast<std::size_t>(registers_[x_register]);
    const auto origin_y = static_cast<std::size_t>(registers_[y_register]);
    for (std::size_t row = 0; row < height; ++row) {
        const auto sprite = memory_[static_cast<std::size_t>(index_) + row];
        for (std::size_t bit = 0; bit < 8U; ++bit) {
            if ((sprite & (0x80U >> bit)) == 0U) {
                continue;
            }
            auto x = origin_x + bit;
            auto y = origin_y + row;
            if (quirks_.sprites_wrap) {
                x %= display_width;
                y %= display_height;
            } else if (x >= display_width || y >= display_height) {
                continue;
            }

            auto& pixel = display_[y * display_width + x];
            if (pixel != 0U) {
                registers_[0xFU] = 1U;
            }
            pixel ^= 1U;
        }
    }
}

void Chip8::execute(const std::uint16_t opcode) {
    const auto family = static_cast<std::uint8_t>((opcode & 0xF000U) >> 12U);
    const auto x = static_cast<std::uint8_t>((opcode & 0x0F00U) >> 8U);
    const auto y = static_cast<std::uint8_t>((opcode & 0x00F0U) >> 4U);
    const auto n = static_cast<std::uint8_t>(opcode & 0x000FU);
    const auto kk = static_cast<std::uint8_t>(opcode & 0x00FFU);
    const auto nnn = static_cast<std::uint16_t>(opcode & 0x0FFFU);
    const auto invalid = [this, opcode] {
        throw ExecutionError("unsupported opcode " + hexadecimal(opcode) + " at " +
                             hexadecimal(static_cast<std::uint16_t>(pc_ - 2U)));
    };

    switch (family) {
    case 0x0:
        if (opcode == 0x00E0U) {
            display_.fill(0U);
        } else if (opcode == 0x00EEU) {
            if (stack_pointer_ == 0U) {
                throw ExecutionError("stack underflow on 00EE at " +
                                     hexadecimal(static_cast<std::uint16_t>(pc_ - 2U)));
            }
            --stack_pointer_;
            pc_ = stack_[stack_pointer_];
        }
        // 0NNN is the original RCA 1802 SYS call. Modern hosts safely ignore it.
        return;
    case 0x1:
        pc_ = nnn;
        return;
    case 0x2:
        if (stack_pointer_ >= stack_.size()) {
            throw ExecutionError("stack overflow on CALL at " +
                                 hexadecimal(static_cast<std::uint16_t>(pc_ - 2U)));
        }
        stack_[stack_pointer_] = pc_;
        ++stack_pointer_;
        pc_ = nnn;
        return;
    case 0x3:
        if (registers_[x] == kk) {
            pc_ = static_cast<std::uint16_t>(pc_ + 2U);
        }
        return;
    case 0x4:
        if (registers_[x] != kk) {
            pc_ = static_cast<std::uint16_t>(pc_ + 2U);
        }
        return;
    case 0x5:
        if (n != 0U) {
            return invalid();
        }
        if (registers_[x] == registers_[y]) {
            pc_ = static_cast<std::uint16_t>(pc_ + 2U);
        }
        return;
    case 0x6:
        registers_[x] = kk;
        return;
    case 0x7:
        registers_[x] = static_cast<std::uint8_t>(registers_[x] + kk);
        return;
    case 0x8: {
        const auto vx = registers_[x];
        const auto vy = registers_[y];
        switch (n) {
        case 0x0:
            registers_[x] = vy;
            return;
        case 0x1:
            registers_[x] = static_cast<std::uint8_t>(vx | vy);
            return;
        case 0x2:
            registers_[x] = static_cast<std::uint8_t>(vx & vy);
            return;
        case 0x3:
            registers_[x] = static_cast<std::uint8_t>(vx ^ vy);
            return;
        case 0x4: {
            const auto sum = static_cast<unsigned int>(vx) + static_cast<unsigned int>(vy);
            registers_[x] = static_cast<std::uint8_t>(sum & 0xFFU);
            registers_[0xFU] = static_cast<std::uint8_t>(sum > 0xFFU);
            return;
        }
        case 0x5:
            registers_[x] = static_cast<std::uint8_t>(vx - vy);
            registers_[0xFU] = static_cast<std::uint8_t>(vx >= vy);
            return;
        case 0x6: {
            const auto source = quirks_.shift_uses_vy ? vy : vx;
            registers_[x] = static_cast<std::uint8_t>(source >> 1U);
            registers_[0xFU] = static_cast<std::uint8_t>(source & 0x01U);
            return;
        }
        case 0x7:
            registers_[x] = static_cast<std::uint8_t>(vy - vx);
            registers_[0xFU] = static_cast<std::uint8_t>(vy >= vx);
            return;
        case 0xE: {
            const auto source = quirks_.shift_uses_vy ? vy : vx;
            registers_[x] = static_cast<std::uint8_t>(source << 1U);
            registers_[0xFU] = static_cast<std::uint8_t>((source >> 7U) & 0x01U);
            return;
        }
        default:
            return invalid();
        }
    }
    case 0x9:
        if (n != 0U) {
            return invalid();
        }
        if (registers_[x] != registers_[y]) {
            pc_ = static_cast<std::uint16_t>(pc_ + 2U);
        }
        return;
    case 0xA:
        index_ = nnn;
        return;
    case 0xB: {
        const auto offset_register = quirks_.jump_uses_vx ? x : 0U;
        const auto target = static_cast<unsigned int>(nnn) + registers_[offset_register];
        if (target >= memory_size) {
            throw ExecutionError("offset jump leaves CHIP-8 memory");
        }
        pc_ = static_cast<std::uint16_t>(target);
        return;
    }
    case 0xC:
        registers_[x] = static_cast<std::uint8_t>(random_byte() & kk);
        return;
    case 0xD:
        draw_sprite(x, y, n);
        return;
    case 0xE:
        if (registers_[x] >= keys_.size()) {
            throw ExecutionError("key register V" + std::to_string(x) + " is outside 0x0..0xF");
        }
        if (kk == 0x9EU) {
            if (keys_[registers_[x]]) {
                pc_ = static_cast<std::uint16_t>(pc_ + 2U);
            }
            return;
        }
        if (kk == 0xA1U) {
            if (!keys_[registers_[x]]) {
                pc_ = static_cast<std::uint16_t>(pc_ + 2U);
            }
            return;
        }
        return invalid();
    case 0xF:
        switch (kk) {
        case 0x07:
            registers_[x] = delay_timer_;
            return;
        case 0x0A:
            for (std::size_t key = 0; key < keys_.size(); ++key) {
                if (keys_[key]) {
                    registers_[x] = static_cast<std::uint8_t>(key);
                    waiting_for_key_ = false;
                    return;
                }
            }
            pc_ = static_cast<std::uint16_t>(pc_ - 2U);
            waiting_for_key_ = true;
            return;
        case 0x15:
            delay_timer_ = registers_[x];
            return;
        case 0x18:
            sound_timer_ = registers_[x];
            return;
        case 0x1E:
            // CHIP-8 addresses are 12-bit; wrapping avoids creating an invalid host index.
            index_ = static_cast<std::uint16_t>((index_ + registers_[x]) & 0x0FFFU);
            return;
        case 0x29:
            index_ = static_cast<std::uint16_t>(font_start + 5U * (registers_[x] & 0x0FU));
            return;
        case 0x33:
            require_memory_range(index_, 3U, "BCD store");
            memory_[index_] = static_cast<std::uint8_t>(registers_[x] / 100U);
            memory_[static_cast<std::size_t>(index_) + 1U] =
                static_cast<std::uint8_t>((registers_[x] / 10U) % 10U);
            memory_[static_cast<std::size_t>(index_) + 2U] =
                static_cast<std::uint8_t>(registers_[x] % 10U);
            return;
        case 0x55:
            require_memory_range(index_, static_cast<std::size_t>(x) + 1U, "register store");
            std::copy_n(registers_.begin(), static_cast<std::size_t>(x) + 1U,
                        memory_.begin() + index_);
            if (quirks_.load_store_increment_i) {
                index_ = static_cast<std::uint16_t>(index_ + x + 1U);
            }
            return;
        case 0x65:
            require_memory_range(index_, static_cast<std::size_t>(x) + 1U, "register load");
            std::copy_n(memory_.begin() + index_, static_cast<std::size_t>(x) + 1U,
                        registers_.begin());
            if (quirks_.load_store_increment_i) {
                index_ = static_cast<std::uint16_t>(index_ + x + 1U);
            }
            return;
        default:
            return invalid();
        }
    default:
        return invalid();
    }
}

} // namespace chip8
