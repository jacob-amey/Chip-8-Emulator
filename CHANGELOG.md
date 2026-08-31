# Changelog

All notable changes follow a simplified Keep a Changelog structure. The project uses
semantic versioning for documented releases.

## [1.1.0] - 2026-08-31

### Changed

- BytePong is now a single-player game with a deterministic, deliberately beatable CPU
  controlling the right paddle.
- BytePong retains its court and incrementally XOR-updates moving sprites, eliminating the
  recurring full-frame clear that could appear as display strobe.
- Added instruction-by-instruction frame-stability and autonomous-CPU regression coverage,
  plus a fresh gameplay capture and updated controls documentation.

## [1.0.0] - 2026-08-30

### Added

- Complete standard CHIP-8 core with COSMAC VIP and CHIP-48 profiles
- SDL2 graphics, keypad input, independent timing, buzzer, fullscreen, and screenshots
- Validated CLI, optional instruction trace, deterministic PRNG configuration
- Original two-player BytePong source, generator, ROM, and screenshot
- Headless opcode, compatibility, scheduling, CLI, builder, and game tests
- SDL platform and end-to-end process integration tests
- Release identity through `--version` and a Finder-launchable macOS app bundle
- Debug/Release/sanitizer verification, format/static-analysis scripts, a measured 90%
  production coverage gate, clean-checkout verification, and Linux/macOS/Windows CI
- Sanitizer-backed bytecode fuzzing for both compatibility profiles, with libFuzzer in Linux
  CI and a deterministic mutation fallback for toolchains without its runtime
- Architecture, specification, reviewer, testing, portfolio, contribution, license, and
  decision docs
