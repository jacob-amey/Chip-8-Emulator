/**
 * @file bytepong_program.cpp
 * @brief Human-readable, typed source for the original player-versus-CPU BytePong game.
 *
 * Register map:
 *   V2/V3 = left/right paddle Y, V4/V5 = ball X/Y, V6/V7 = signed ball deltas,
 *   V8/V9 = player/CPU scores, VA = comparison scratch, VB = movement timer,
 *   VC = CPU reaction cadence.
 * V0, V1, VD, VE, and VF are coordinate, direction-mask, audio, and flag scratch registers.
 */
#include "chip8/bytepong_program.hpp"

#include "chip8/rom_builder.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace chip8::bytepong {
namespace {

using rom::RomBuilder;

// The HUD is drawn into the same 64x32 framebuffer as gameplay. Keeping its geometry named
// makes score updates agree with startup and documents the deliberately symmetric layout.
constexpr std::uint8_t divider_x = 31U;
constexpr std::uint8_t player_score_x = 13U;
constexpr std::uint8_t cpu_score_x = 46U;
constexpr std::uint8_t score_y = 8U;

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

void subtract_register(RomBuilder& out, const std::uint8_t target, const std::uint8_t source) {
    out.instruction(static_cast<std::uint16_t>(0x8005U | reg(target) | nibble(source)));
}

void skip_equal(RomBuilder& out, const std::uint8_t target, const std::uint8_t value) {
    out.instruction(static_cast<std::uint16_t>(0x3000U | reg(target) | value));
}

void skip_not_equal(RomBuilder& out, const std::uint8_t target, const std::uint8_t value) {
    out.instruction(static_cast<std::uint16_t>(0x4000U | reg(target) | value));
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

void jump_if_registers_equal(RomBuilder& out, const std::uint8_t left, const std::uint8_t right,
                             std::string label) {
    // 9XY0 skips the following jump when the registers differ, leaving the jump to execute only
    // for equality. This keeps the game source readable without growing the builder into a DSL.
    out.instruction(static_cast<std::uint16_t>(0x9000U | reg(left) | nibble(right)));
    jump(out, std::move(label));
}

} // namespace

std::vector<std::uint8_t> build_rom() {
    RomBuilder out;

    out.label("start");
    out.instruction(0x00E0U); // Reset is the only full clear; ordinary frames retain the court.
    load(out, 2U, 12U);
    load(out, 3U, 12U);
    load(out, 4U, 31U);
    load(out, 5U, 15U);
    load(out, 6U, 1U);
    load(out, 7U, 1U);
    load(out, 8U, 0U);
    load(out, 9U, 0U);
    load(out, 0xCU, 0U);
    load(out, 0xBU, 20U);
    out.instruction(0xFB15U); // Give the player and CPU a moment before the first serve.

    // Draw the persistent court once. Moving objects erase and redraw themselves with XOR,
    // preventing the host renderer from ever observing a full-frame clear during gameplay.
    set_index(out, "net_sprite");
    load(out, 0U, divider_x);
    load(out, 1U, 0U);
    draw(out, 0U, 1U, 12U);
    load(out, 1U, 12U);
    draw(out, 0U, 1U, 12U);
    load(out, 1U, 24U);
    draw(out, 0U, 1U, 8U);

    // Compact 3x5 lettering makes player ownership obvious without requiring host-rendered
    // overlays. PLAYER is split into three 8-pixel slices and CPU into two because CHIP-8
    // sprites are at most eight pixels wide.
    set_index(out, "player_label_left");
    load(out, 0U, 4U);
    load(out, 1U, 1U);
    draw(out, 0U, 1U, 5U);
    set_index(out, "player_label_middle");
    load(out, 0U, 12U);
    draw(out, 0U, 1U, 5U);
    set_index(out, "player_label_right");
    load(out, 0U, 20U);
    draw(out, 0U, 1U, 5U);
    set_index(out, "cpu_label_left");
    load(out, 0U, 42U);
    draw(out, 0U, 1U, 5U);
    set_index(out, "cpu_label_right");
    load(out, 0U, 50U);
    draw(out, 0U, 1U, 5U);

    out.instruction(0xF829U);
    load(out, 0U, player_score_x);
    load(out, 1U, score_y);
    draw(out, 0U, 1U, 5U);
    out.instruction(0xF929U);
    load(out, 0U, cpu_score_x);
    draw(out, 0U, 1U, 5U);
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

    out.label("game_loop");
    // Hex key 0 resets immediately, even while the movement timer is waiting.
    load(out, 0U, 0x0U);
    skip_if_key_not_pressed(out, 0U);
    jump(out, "start");

    // Movement occurs at 30 Hz independently of CPU execution frequency. Key polling remains
    // responsive because the reset key is checked on every pass through this short wait loop.
    out.instruction(0xFB07U);
    skip_equal(out, 0xBU, 0U);
    jump(out, "game_loop");
    load(out, 0xBU, 2U);
    out.instruction(0xFB15U);

    // The human controls the left paddle; the right paddle is updated by a deliberately
    // beatable CPU that reacts on every other movement tick.
    load(out, 0U, 0x1U);
    skip_if_key_not_pressed(out, 0U);
    call(out, "left_up");
    load(out, 0U, 0x4U);
    skip_if_key_not_pressed(out, 0U);
    call(out, "left_down");
    call(out, "cpu_update");
    call(out, "ball_update");
    jump(out, "game_loop");

    out.label("ball_update");
    // Test the next horizontal cell before moving. The ball therefore bounces adjacent to a
    // paddle instead of XORing through it, which keeps persistent sprite updates reversible.
    skip_equal(out, 6U, 0xFFU);
    jump(out, "check_right_paddle");
    skip_not_equal(out, 4U, 3U);
    call(out, "check_left_paddle");
    jump(out, "check_walls");
    out.label("check_right_paddle");
    skip_equal(out, 6U, 1U);
    jump(out, "check_walls");
    skip_not_equal(out, 4U, 60U);
    call(out, "check_cpu_paddle");

    out.label("check_walls");
    skip_equal(out, 5U, 0U);
    jump(out, "check_bottom_wall");
    load(out, 7U, 1U);
    out.label("check_bottom_wall");
    skip_equal(out, 5U, 31U);
    jump(out, "move_ball");
    load(out, 7U, 0xFFU);

    // A goal is known one cell before the edge. Scoring can erase the old ball and replace the
    // digit without exposing an intermediate full-frame clear.
    out.label("move_ball");
    skip_equal(out, 6U, 0xFFU);
    jump(out, "check_player_goal");
    skip_equal(out, 4U, 1U);
    jump(out, "move_ball_sprite");
    call(out, "cpu_scores");
    out.instruction(0x00EEU);
    out.label("check_player_goal");
    skip_equal(out, 6U, 1U);
    jump(out, "move_ball_sprite");
    skip_equal(out, 4U, 62U);
    jump(out, "move_ball_sprite");
    call(out, "player_scores");
    out.instruction(0x00EEU);

    out.label("move_ball_sprite");
    set_index(out, "ball_sprite");
    copy(out, 0U, 4U);
    copy(out, 1U, 5U);
    draw(out, 0U, 1U, 1U); // Erase the old ball.
    add_register(out, 4U, 6U);
    add_register(out, 5U, 7U);
    copy(out, 0U, 4U);
    copy(out, 1U, 5U);
    draw(out, 0U, 1U, 1U); // Draw the new ball immediately after updating its coordinates.
    out.instruction(0x00EEU);

    out.label("left_up");
    skip_not_equal(out, 2U, 0U);
    out.instruction(0x00EEU);
    set_index(out, "paddle_sprite");
    load(out, 0U, 2U);
    copy(out, 1U, 2U);
    draw(out, 0U, 1U, 5U);
    add(out, 2U, 0xFFU);
    copy(out, 1U, 2U);
    draw(out, 0U, 1U, 5U);
    out.instruction(0x00EEU);
    out.label("left_down");
    skip_not_equal(out, 2U, 27U);
    out.instruction(0x00EEU);
    set_index(out, "paddle_sprite");
    load(out, 0U, 2U);
    copy(out, 1U, 2U);
    draw(out, 0U, 1U, 5U);
    add(out, 2U, 1U);
    copy(out, 1U, 2U);
    draw(out, 0U, 1U, 5U);
    out.instruction(0x00EEU);

    out.label("right_up");
    skip_not_equal(out, 3U, 0U);
    out.instruction(0x00EEU);
    set_index(out, "paddle_sprite");
    load(out, 0U, 61U);
    copy(out, 1U, 3U);
    draw(out, 0U, 1U, 5U);
    add(out, 3U, 0xFFU);
    copy(out, 1U, 3U);
    draw(out, 0U, 1U, 5U);
    out.instruction(0x00EEU);
    out.label("right_down");
    skip_not_equal(out, 3U, 27U);
    out.instruction(0x00EEU);
    set_index(out, "paddle_sprite");
    load(out, 0U, 61U);
    copy(out, 1U, 3U);
    draw(out, 0U, 1U, 5U);
    add(out, 3U, 1U);
    copy(out, 1U, 3U);
    draw(out, 0U, 1U, 5U);
    out.instruction(0x00EEU);

    out.label("cpu_update");
    add(out, 0xCU, 1U);
    skip_equal(out, 0xCU, 2U);
    out.instruction(0x00EEU);
    load(out, 0xCU, 0U);
    copy(out, 0U, 3U);
    add(out, 0U, 2U); // Aim the CPU paddle's center at the ball.
    jump_if_registers_equal(out, 0U, 5U, "cpu_done");
    copy(out, 0xAU, 5U);
    subtract_register(out, 0xAU, 0U);
    skip_equal(out, 0xFU, 0U);
    jump(out, "cpu_down");
    call(out, "right_up");
    out.instruction(0x00EEU);
    out.label("cpu_down");
    call(out, "right_down");
    out.label("cpu_done");
    out.instruction(0x00EEU);

    out.label("check_left_paddle");
    copy(out, 0U, 2U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    out.instruction(0x00EEU);

    out.label("check_cpu_paddle");
    copy(out, 0U, 3U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    add(out, 0U, 1U);
    jump_if_registers_equal(out, 0U, 5U, "paddle_hit");
    out.instruction(0x00EEU);

    out.label("paddle_hit");
    load(out, 0xDU, 0xFEU); // XOR toggles the horizontal delta between +1 and -1 (0xFF).
    xor_register(out, 6U, 0xDU);
    call(out, "beep");
    out.instruction(0x00EEU);

    out.label("beep");
    load(out, 0xEU, 3U);
    out.instruction(0xFE18U);
    out.instruction(0x00EEU);

    out.label("cpu_scores");
    set_index(out, "ball_sprite");
    copy(out, 0U, 4U);
    copy(out, 1U, 5U);
    draw(out, 0U, 1U, 1U);
    out.instruction(0xF929U);
    load(out, 0U, cpu_score_x);
    load(out, 1U, score_y);
    draw(out, 0U, 1U, 5U); // Erase the old CPU score.
    add(out, 9U, 1U);
    skip_equal(out, 9U, 10U);
    jump(out, "cpu_score_ready");
    load(out, 9U, 0U);
    out.label("cpu_score_ready");
    out.instruction(0xF929U);
    draw(out, 0U, 1U, 5U);
    load(out, 6U, 1U);
    call(out, "reset_ball");
    out.instruction(0x00EEU);

    out.label("player_scores");
    set_index(out, "ball_sprite");
    copy(out, 0U, 4U);
    copy(out, 1U, 5U);
    draw(out, 0U, 1U, 1U);
    out.instruction(0xF829U);
    load(out, 0U, player_score_x);
    load(out, 1U, score_y);
    draw(out, 0U, 1U, 5U); // Erase the old player score.
    add(out, 8U, 1U);
    skip_equal(out, 8U, 10U);
    jump(out, "player_score_ready");
    load(out, 8U, 0U);
    out.label("player_score_ready");
    out.instruction(0xF829U);
    draw(out, 0U, 1U, 5U);
    load(out, 6U, 0xFFU);
    call(out, "reset_ball");
    out.instruction(0x00EEU);

    out.label("reset_ball");
    load(out, 4U, 31U);
    load(out, 5U, 15U);
    load(out, 7U, 1U);
    load(out, 0xBU, 24U);
    out.instruction(0xFB15U);
    set_index(out, "ball_sprite");
    copy(out, 0U, 4U);
    copy(out, 1U, 5U);
    draw(out, 0U, 1U, 1U);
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
    out.label("player_label_left");
    constexpr std::array<std::uint8_t, 5> player_label_left{0xC8U, 0xA8U, 0xC8U, 0x88U, 0x8EU};
    out.data(player_label_left);
    out.label("player_label_middle");
    constexpr std::array<std::uint8_t, 5> player_label_middle{0x4AU, 0xAAU, 0xE4U, 0xA4U, 0xA4U};
    out.data(player_label_middle);
    out.label("player_label_right");
    constexpr std::array<std::uint8_t, 5> player_label_right{0xECU, 0x8AU, 0xCCU, 0x8AU, 0xEAU};
    out.data(player_label_right);
    out.label("cpu_label_left");
    constexpr std::array<std::uint8_t, 5> cpu_label_left{0xCCU, 0x8AU, 0x8CU, 0x88U, 0xC8U};
    out.data(cpu_label_left);
    out.label("cpu_label_right");
    constexpr std::array<std::uint8_t, 5> cpu_label_right{0xA0U, 0xA0U, 0xA0U, 0xA0U, 0xE0U};
    out.data(cpu_label_right);

    return out.finish();
}

} // namespace chip8::bytepong
