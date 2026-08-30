/**
 * @file compatibility.hpp
 * @brief Named interpreter profiles and the quirks that distinguish them.
 */
#pragma once

#include <string_view>

namespace chip8 {

/** User-facing compatibility profile names. */
enum class ProfileName { cosmac_vip, chip48 };

/**
 * Behavioral switches for instructions whose historical implementations differ.
 * Keeping these decisions in data makes opcode execution auditable and testable.
 */
struct QuirkConfig {
    bool shift_uses_vy{};
    bool load_store_increment_i{};
    bool jump_uses_vx{};
    bool sprites_wrap{};
};

/** Returns the quirk configuration associated with a named profile. */
[[nodiscard]] QuirkConfig quirks_for(ProfileName profile) noexcept;

/** Returns the stable command-line spelling for a profile. */
[[nodiscard]] std::string_view to_string(ProfileName profile) noexcept;

/** Parses `vip` or `chip48`, throwing std::invalid_argument for other values. */
[[nodiscard]] ProfileName parse_profile(std::string_view value);

} // namespace chip8
