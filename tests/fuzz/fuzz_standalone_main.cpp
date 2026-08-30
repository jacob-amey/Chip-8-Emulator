/**
 * @file fuzz_standalone_main.cpp
 * @brief Deterministic mutation driver for Clang installations without a libFuzzer runtime.
 */
#include "chip8/chip8.hpp"
#include "chip8/rom_loader.hpp"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size);

namespace {

constexpr std::size_t maximum_runs = 1'000'000U;
constexpr std::size_t retained_candidates = 64U;

std::size_t parse_runs(const std::string_view text) {
    std::size_t runs{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), runs);
    if (error != std::errc{} || end != text.data() + text.size() || runs == 0U ||
        runs > maximum_runs) {
        throw std::invalid_argument("runs must be an integer from 1 through 1000000");
    }
    return runs;
}

void mutate(std::vector<std::uint8_t>& candidate, std::mt19937& engine) {
    const auto operation = engine() % 4U;
    const auto index = static_cast<std::size_t>(engine()) % candidate.size();
    if (operation == 0U) {
        candidate[index] ^= static_cast<std::uint8_t>(1U << (engine() % 8U));
    } else if (operation == 1U) {
        candidate[index] = static_cast<std::uint8_t>(engine() & 0xFFU);
    } else if (operation == 2U && candidate.size() < chip8::Chip8::max_rom_size) {
        candidate.insert(candidate.begin() + static_cast<std::ptrdiff_t>(index),
                         static_cast<std::uint8_t>(engine() & 0xFFU));
    } else if (candidate.size() > 1U) {
        candidate.erase(candidate.begin() + static_cast<std::ptrdiff_t>(index));
    }
}

} // namespace

int main(const int argc, const char* const argv[]) {
    try {
        if (argc != 3) {
            std::cerr << "usage: chip8_fuzz SEED_ROM RUNS\n";
            return 2;
        }

        const auto runs = parse_runs(argv[2]);
        std::vector<std::vector<std::uint8_t>> candidates;
        candidates.push_back(chip8::load_rom_file(std::filesystem::path(argv[1])));
        std::mt19937 engine(200U);

        for (std::size_t run = 0U; run < runs; ++run) {
            const auto parent = static_cast<std::size_t>(engine()) % candidates.size();
            auto candidate = candidates[parent];
            mutate(candidate, engine);
            static_cast<void>(LLVMFuzzerTestOneInput(candidate.data(), candidate.size()));
            if (candidates.size() < retained_candidates || run % 257U == 0U) {
                if (candidates.size() == retained_candidates) {
                    candidates[static_cast<std::size_t>(engine()) % candidates.size()] =
                        std::move(candidate);
                } else {
                    candidates.push_back(std::move(candidate));
                }
            }
        }

        std::cout << "standalone mutation driver completed " << runs << " inputs\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "chip8_fuzz: " << error.what() << '\n';
        return 1;
    }
}
