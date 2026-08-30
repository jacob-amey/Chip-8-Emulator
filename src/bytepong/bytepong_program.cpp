/**
 * @file bytepong_program.cpp
 * @brief Human-readable, typed source for the original two-player BytePong game.
 *
 * Register map:
 *   V2/V3 = left/right paddle Y, V4/V5 = ball X/Y, V6/V7 = signed ball deltas,
 *   V8/V9 = scores, VC = draw collision, VD = direction-toggle mask.
 * V0, V1, VB, VE, and VF are scratch, timer, audio, and flag registers.
 */
#include "chip8/bytepong_program.hpp"

#include "chip8/rom_builder.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace chip8::bytepong {
namespace {

using rom::RomBuilder;

constexpr std::uint16_t reg(const std::uint8_t index) {
    return static_cast<std::uint16_t>(static_cast<unsigned int>(index) * 0x100U);
}

constexpr std::uint16_t nibble(const std::uint8_t value) {
    return static_cast<std::uint16_t>(static_cast<unsigned int>(value) * 0x10U);
}

void load(RomBuilder& out, const std::uint8_t target, const std::uint8_t value) {
    out.instruction(static_cast<std::uint16_t>(0x6000U | reg(target) | value));
}

void add(RomBuilder& out, const std::uint8_t target, const std::uint8_t value) {
    out.instruction(static_cast<std::uint16_t>(0x7000U | reg(target) | value));
}

void copy(RomBuilder& out, const std::uint8_t target, const std::uint8_t source) {
    out.instruction(static_cast<std::uint16_t>(0x8000U | reg(target) | nibble(source)));
}

void xor_register(RomBuilder& out, const std::uint8_t target, const std::uint8_t source) {
    out.instruction(static_cast<std::uint16_t>(0x8003U | reg(target) | nibble(source)));
}

void add_register(RomBuilder& out, const std::uint8_t target, const std::uint8_t source) {
    out.instruction(static_cast<std::uint16_t>(0x8004U | reg(target) | nibble(source)));
}

void skip_equal(RomBuilder& out, const std::uint8_t target, const std::uint8_t value) {
    out.instruction(static_cast<std::uint16_t>(0x3000U | reg(target) | value));
}

void skip_if_key_not_pressed(RomBuilder& out, const std::uint8_t key_register) {
    out.instruction(static_cast<std::uint16_t>(0xE0A1U | reg(key_register)));
}

void jump(RomBuilder& out, std::string label) {
    out.address_instruction(0x1000U, std::move(label));
}

void call(RomBuilder& out, std::string label) {
    out.address_instruction(0x2000U, std::move(label));
}

void set_index(RomBuilder& out, std::string label) {
    out.address_instruction(0xA000U, std::move(label));
}

void draw(RomBuilder& out, const std::uint8_t x_register, const std::uint8_t y_register,
          const std::uint8_t height) {
    out.instruction(
        static_cast<std::uint16_t>(0xD000U | reg(x_register) | nibble(y_register) | height));
}

} // namespace

std::vector<std::uint8_t> build_rom() {
    RomBuilder out;

    out.label("start");
    out.instruction(0x00E0U); // A reset key returns here for a visibly clean restart.
    load(out, 2U, 12U);
    load(out, 3U, 12U);
    load(out, 4U, 31U);
    load(out, 5U, 15U);
    load(out, 6U, 1U);
    load(out, 7U, 1U);
    load(out, 8U, 0U);
    load(out, 9U, 0U);
    load(out, 0xDU, 0xFEU); // XOR toggles signed deltas between +1 and -1 (0xFF).
    load(out, 0xBU, 20U);
    out.instruction(0xFB15U); // Give both players a moment before the first serve.

    out.label("frame");
    out.instruction(0x00E0U);

    // Paddles are drawn before the ball, so the ball's VF is a precise paddle hit test.
    load(out, 0U, 2U);
    copy(out, 1U, 2U);
    set_index(out, "paddle_sprite");
    draw(out, 0U, 1U, 5U);
    load(out, 0U, 61U);
    copy(out, 1U, 3U);
    draw(out, 0U, 1U, 5U);
    copy(out, 0U, 4U);
    copy(out, 1U, 5U);
    set_index(out, "ball_sprite");
    draw(out, 0U, 1U, 1U);
    copy(out, 0xCU, 0xFU); // Preserve collision before decorative drawing changes VF.

    set_index(out, "net_sprite");
    load(out, 0U, 31U);
    load(out, 1U, 8U);
    draw(out, 0U, 1U, 12U);
    load(out, 1U, 20U);
    draw(out, 0U, 1U, 12U);

    // Scores use the emulator's built-in hexadecimal font through FX29.
    out.instruction(0xF829U);
    load(out, 0U, 24U);
    load(out, 1U, 1U);
    draw(out, 0U, 1U, 5U);
    out.instruction(0xF929U);
    load(out, 0U, 36U);
    draw(out, 0U, 1U, 5U);

    // Hex keypad: left player 1/4, right player C/D, and 0 resets the match.
    load(out, 0U, 0x1U);
    skip_if_key_not_pressed(out, 0U);
    call(out, "left_up");
    load(out, 0U, 0x4U);
    skip_if_key_not_pressed(out, 0U);
    call(out, "left_down");
    load(out, 0U, 0xCU);
    skip_if_key_not_pressed(out, 0U);
    call(out, "right_up");
    load(out, 0U, 0xDU);
    skip_if_key_not_pressed(out, 0U);
    call(out, "right_down");
    load(out, 0U, 0x0U);
    skip_if_key_not_pressed(out, 0U);
    jump(out, "start");

    // The delay timer throttles movement independently of CPU execution frequency.
    out.instruction(0xFB07U);
    skip_equal(out, 0xBU, 0U);
    jump(out, "frame");
    load(out, 0xBU, 2U);
    out.instruction(0xFB15U);

    // A paddle hit reverses horizontal direction and emits a short sound pulse.
    skip_equal(out, 0xCU, 0U);
    xor_register(out, 6U, 0xDU);
    skip_equal(out, 0xCU, 0U);
    call(out, "beep");

    skip_equal(out, 5U, 0U);
    jump(out, "check_bottom_wall");
    load(out, 7U, 1U);
    out.label("check_bottom_wall");
    skip_equal(out, 5U, 31U);
    jump(out, "move_ball");
    load(out, 7U, 0xFFU);

    out.label("move_ball");
    add_register(out, 4U, 6U);
    add_register(out, 5U, 7U);

    skip_equal(out, 4U, 0U);
    jump(out, "check_right_goal");
    call(out, "right_scores");
    jump(out, "frame");
    out.label("check_right_goal");
    skip_equal(out, 4U, 63U);
    jump(out, "frame");
    call(out, "left_scores");
    jump(out, "frame");

    out.label("left_up");
    skip_equal(out, 2U, 0U);
    add(out, 2U, 0xFFU);
    out.instruction(0x00EEU);
    out.label("left_down");
    skip_equal(out, 2U, 27U);
    add(out, 2U, 1U);
    out.instruction(0x00EEU);
    out.label("right_up");
    skip_equal(out, 3U, 0U);
    add(out, 3U, 0xFFU);
    out.instruction(0x00EEU);
    out.label("right_down");
    skip_equal(out, 3U, 27U);
    add(out, 3U, 1U);
    out.instruction(0x00EEU);

    out.label("beep");
    load(out, 0xEU, 3U);
    out.instruction(0xFE18U);
    out.instruction(0x00EEU);

    out.label("right_scores");
    add(out, 9U, 1U);
    skip_equal(out, 9U, 10U);
    jump(out, "right_score_ready");
    load(out, 9U, 0U);
    out.label("right_score_ready");
    load(out, 6U, 1U);
    call(out, "reset_ball");
    out.instruction(0x00EEU);

    out.label("left_scores");
    add(out, 8U, 1U);
    skip_equal(out, 8U, 10U);
    jump(out, "left_score_ready");
    load(out, 8U, 0U);
    out.label("left_score_ready");
    load(out, 6U, 0xFFU);
    call(out, "reset_ball");
    out.instruction(0x00EEU);

    out.label("reset_ball");
    load(out, 4U, 31U);
    load(out, 5U, 15U);
    load(out, 7U, 1U);
    load(out, 0xBU, 24U);
    out.instruction(0xFB15U);
    call(out, "beep");
    out.instruction(0x00EEU);

    out.label("paddle_sprite");
    constexpr std::array<std::uint8_t, 5> paddle{0x80U, 0x80U, 0x80U, 0x80U, 0x80U};
    out.data(paddle);
    out.label("ball_sprite");
    constexpr std::array<std::uint8_t, 1> ball{0x80U};
    out.data(ball);
    out.label("net_sprite");
    constexpr std::array<std::uint8_t, 12> net{0x80U, 0x00U, 0x80U, 0x00U, 0x80U, 0x00U,
                                               0x80U, 0x00U, 0x80U, 0x00U, 0x80U, 0x00U};
    out.data(net);

    return out.finish();
}

} // namespace chip8::bytepong
