/** @file compatibility.cpp */
#include "chip8/compatibility.hpp"

#include <stdexcept>
#include <string>

namespace chip8 {

QuirkConfig quirks_for(const ProfileName profile) noexcept {
    switch (profile) {
    case ProfileName::cosmac_vip:
        return {.shift_uses_vy = true,
                .load_store_increment_i = true,
                .jump_uses_vx = false,
                .sprites_wrap = true};
    case ProfileName::chip48:
        return {.shift_uses_vy = false,
                .load_store_increment_i = false,
                .jump_uses_vx = true,
                .sprites_wrap = false};
    }
    return {};
}

std::string_view to_string(const ProfileName profile) noexcept {
    return profile == ProfileName::cosmac_vip ? "vip" : "chip48";
}

ProfileName parse_profile(const std::string_view value) {
    if (value == "vip") {
        return ProfileName::cosmac_vip;
    }
    if (value == "chip48") {
        return ProfileName::chip48;
    }
    throw std::invalid_argument("unknown compatibility profile '" + std::string(value) +
                                "' (expected vip or chip48)");
}

} // namespace chip8
