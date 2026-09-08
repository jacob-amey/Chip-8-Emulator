# Changelog

All notable changes follow a simplified Keep a Changelog structure. The project uses
semantic versioning for documented releases.

## [1.4.0] - 2026-09-08

### Added

- Added reproducible Linux/macOS GitHub release packaging with ROM verification, SHA-256
  checksums, manually downloadable artifacts, and tag-driven GitHub Releases.
- Added structured bug and feature issue forms, a pull-request template, a security policy,
  grouped Dependabot updates, and a public-repository invariant check.
- Added Linux quick-start and GitHub publication, repository-settings, and release guidance.

### Changed

- Pinned every GitHub Action to an immutable commit and added CI concurrency and job timeouts.
- Included the changelog, contribution guide, and security policy in install packages.

## [1.3.1] - 2026-09-01

### Changed

- Removed the BytePong `PLAYER` and `CPU` sprites to reclaim limited 64×32 playfield space.
- Moved each score to the top center of its respective field half.
- Added pixel-exact regression coverage for the compact HUD and replaced the gameplay
  screenshot with a genuine capture from the updated ROM.

## [1.3.0] - 2026-09-01

### Changed

- Extended BytePong's dashed center divider through all 32 display rows.
- Centered the player and CPU scores horizontally within their respective field halves.
- Added compact ROM-rendered `PLAYER` and `CPU` labels so control ownership is immediately
  visible without a host-specific overlay.
- Added pixel-exact framebuffer regression coverage and replaced the gameplay screenshot with
  a genuine SDL capture of the labeled court.

## [1.2.0] - 2026-08-31

### Added

- Added profile-aware linear ROM disassembly through `--disassemble`, including stable
  address/byte columns, explicit unsupported-word and trailing-byte directives, and exit before
  SDL initialization.
- Added canonical mnemonics to live instruction traces without adding work to normal execution.
- Added focused formatting and quirk tests plus exhaustive support-classification agreement
  with real execution across all 65,536 opcode encodings.

### Changed

- Expanded the architecture, specification, testing, reviewer, contribution, and portfolio
  documentation with the diagnostic design and its deliberate linear-sweep limitation.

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
