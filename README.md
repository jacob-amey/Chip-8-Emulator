# ByteChip8

ByteChip8 is a modern C++20 CHIP-8 emulator built as a compact systems-programming
portfolio project. It pairs a deterministic, SDL-free emulation core with a narrow SDL2
platform layer and ships with **BytePong**, an original player-versus-CPU game generated from
human-readable typed source.

![BytePong gameplay captured from the running SDL renderer](docs/assets/bytepong-gameplay.png)

The screenshot above is an actual 768×384 nearest-neighbor capture from the running
application. The score, paddles, ball, and center line were produced by the generated
`bytepong.ch8` ROM through the emulator's normal instruction loop. The top-centered 3–0
score, full-height divider, and tracked right paddle are deterministic gameplay state from
the built-in CPU opponent.

Reviewing the project for an internship? The [two-minute reviewer guide](docs/REVIEWER_GUIDE.md)
points to the most representative design, implementation, and test code.

## Features

- Complete standard CHIP-8 instruction set and 4 KB memory model
- Platform-independent machine core with no SDL or wall-clock dependencies
- COSMAC VIP and CHIP-48 quirk profiles covering shifts, `FX55`/`FX65`, `BNNN`, and
  sprite edge behavior
- Seedable or injectable random source and independent 60 Hz timers
- Strict ROM validation, stack/memory bounds checks, and actionable errors
- Crisp integer-scaled 64×32 SDL2 rendering in a restrained retro palette
- Responsive hexadecimal keypad input, pause, reset, fullscreen, mute, and clean exit
- Profile-aware linear ROM disassembly that runs without initializing SDL
- Low-overhead optional instruction trace with VM state and canonical mnemonics
- Callback-driven 440 Hz buzzer that follows the sound timer
- Original, reproducibly generated player-versus-CPU BytePong ROM
- Compact BytePong HUD with top-centered side scores and a full-height divider
- Persistent XOR sprite updates that keep the court stable instead of flashing between frames
- Finder-launchable `ByteChip8.app` on macOS, with BytePong embedded in the bundle
- 55 named core/platform cases, four cross-platform process checks, and a macOS bundle smoke
  check, including exhaustive classification of all 65,536 opcode encodings
- A bounded bytecode fuzz target that exercises both compatibility profiles with
  sanitizer instrumentation
- Debug, Release, ASan/UBSan, fuzz, format, static-analysis, coverage, clean-clone, and
  ROM-reproduction automation across Linux, macOS, and a core-only Windows job

## Build and run

### macOS

Prerequisites:

- Apple Command Line Tools (`xcode-select --install` if needed)
- CMake 3.25 or newer
- SDL2 2.32.10
- Optional for formatting: clang-format 21.1.8
- Optional for coverage: Clang, `llvm-cov`, `llvm-profdata`, and Python 3
- Optional for coverage-guided fuzzing: Clang with the libFuzzer compiler runtime

Homebrew provides the required build tools without modifying this repository:

```sh
brew install cmake sdl2
```

Configure and build with the checked-in strict-warning preset:

```sh
cmake --preset debug -DCMAKE_PREFIX_PATH="$(brew --prefix sdl2)"
cmake --build --preset debug --parallel
ctest --preset debug
./build/debug/bytechip8
```

SDL 2.32.10 is pinned because it is the mature SDL2 maintenance line used for this
project’s local verification. If that exact package is not discoverable, CMake downloads
the official source archive and verifies its SHA-256 digest before building it under the
ignored build directory. Use `-DCHIP8_FETCH_SDL=OFF` to require a system package.

### Ubuntu Linux

Install a compiler, CMake, and SDL2 development headers, then use the same presets:

```sh
sudo apt-get update
sudo apt-get install -y build-essential cmake libsdl2-dev
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
./build/debug/bytechip8
```

If the distribution does not provide SDL2 2.32.10 exactly, CMake uses the same pinned,
digest-verified source fallback described above. A display server is required for interactive
use; the automated SDL tests use dummy video and audio drivers.

## Run

No ROM argument launches BytePong:

```sh
./build/debug/bytechip8
```

Run another ROM, choose a profile, and enable tracing:

```sh
./build/debug/bytechip8 --rom path/to/program.ch8 --profile vip --hz 700 --trace
```

Inspect a ROM without opening a window or initializing SDL:

```sh
./build/debug/bytechip8 --rom path/to/program.ch8 --profile chip48 --disassemble
```

The listing includes virtual addresses, source bytes, canonical mnemonics, and effective
profile behavior. Unsupported words and an odd trailing byte are preserved as directives;
because CHIP-8 files do not identify code separately from sprite data, the command performs
an honest linear sweep rather than claiming control-flow reachability.

Useful configuration examples:

```sh
./build/debug/bytechip8 --scale 16 --seed 42 --mute
./build/debug/bytechip8 --version
./build/debug/bytechip8 --help
```

On macOS the same build also produces `build/debug/ByteChip8.app`. Open it from Finder or
with the normal macOS application launcher; the generated BytePong ROM is embedded in the
bundle, so no ROM argument is required.

### Runtime controls

The physical keyboard maps to the conventional CHIP-8 keypad layout:

```text
CHIP-8          Keyboard
1 2 3 C         1 2 3 4
4 5 6 D         Q W E R
7 8 9 E         A S D F
A 0 B F         Z X C V
```

- `Space`: pause/resume
- `F2`: reload and reset the current ROM
- `F11`: toggle desktop fullscreen
- `M`: toggle buzzer mute
- `F12`: capture `bytepong-screenshot.bmp`
- `Escape`: clean exit

BytePong uses `1`/`Q` for your left paddle and `X` to reset the match and both scores. The
right paddle is controlled by a deliberately beatable CPU that tracks the ball every other
movement tick. The scores sit at the top center of their respective halves, leaving the rest
of the field open for play. Play continues indefinitely, and scores roll from 9 back to 0.

## Compatibility profiles

| Behavior | `chip48` (default) | `vip` |
| --- | --- | --- |
| `8XY6`, `8XYE` source | `VX` | `VY` |
| `FX55`, `FX65` effect on `I` | Preserve `I` | Increment past transferred range |
| `BNNN` offset register | Opcode-selected `VX` | `V0` |
| Sprite edges | Clip | Wrap |

The default makes BytePong's edge behavior predictable and suits many later CHIP-8 ROMs.
Use `--profile vip` for programs written against the original interpreter conventions.
See [the implemented specification](docs/CHIP8_SPEC.md) for exact semantics.

## Architecture

The composition root owns the ROM bytes, virtual machine, scheduler, and SDL platform.
The host converts elapsed time to CPU work and separate timer ticks; the core never reads
a clock, sleeps, renders, or opens audio. SDL events are translated into virtual key state
and runtime commands at the boundary.

| Component | Responsibility |
| --- | --- |
| `chip8_core` | State, fetch/decode/execute, profile-aware disassembly, ROM validation, scheduler |
| `chip8_cli` | Validated command-line options and help text |
| `chip8_sdl` | Window, integer renderer, input mapping, buzzer, timing sleep, capture |
| `chip8_bytepong` | Focused address fixups and typed BytePong program source |
| `bytechip8` | Ownership and application loop only |
| `ByteChip8.app` | macOS packaging of the same frontend with an embedded default ROM |

[Architecture details and Mermaid diagram](docs/ARCHITECTURE.md)

## Testing and verification

Run the normal suite:

```sh
ctest --test-dir build/debug --output-on-failure
```

Reproduce the committed game ROM byte for byte:

```sh
scripts/reproduce_bytepong.sh
```

Run the complete clean verification gate (Debug, Release, sanitizers, format, static
analysis, bounded fuzzing, 90% line-coverage gate, tests, and reproduction):

```sh
scripts/verify.sh
```

Exercise arbitrary CHIP-8 bytecode under ASan and UBSan. The script uses libFuzzer when its
Clang runtime is installed and otherwise runs the same target through the deterministic
mutation driver:

```sh
scripts/fuzz.sh
CHIP8_FUZZ_RUNS=100000 scripts/fuzz.sh
```

Generate a terminal coverage summary and optional browsable report:

```sh
scripts/coverage.sh
scripts/coverage.sh --html
```

After committing, prove that no ignored or untracked local file is required:

```sh
scripts/verify_clean_checkout.sh
```

Create a versioned ZIP install image after a Release build:

```sh
cmake --build build/release --target package
```

The binary package contains the CLI executable, macOS app bundle when built on Apple,
BytePong ROM, README, changelog, contribution and security policies, license, notices, and
documentation. The local bundle embeds BytePong but is intentionally unsigned and not
notarized, and it expects an SDL2 2.32.10-compatible shared runtime on the destination.

Version tags also drive a least-privilege GitHub Actions release workflow. It independently
builds and tests Linux and macOS packages, verifies BytePong, and publishes SHA-256 checksums.
See the [GitHub publication and release guide](docs/GITHUB.md) before creating a remote or tag.

The script discovers a project-local CMake used during the original verification or a
normal `cmake` on `PATH`. Set `CMAKE_BIN`, `CLANG_FORMAT`, or `CXX_ANALYZER` to select
specific tools. See [testing strategy](docs/TESTING.md) and the
[recorded local results](docs/VERIFICATION.md).

## Repository structure

```text
include/chip8/          Public core and ROM-builder interfaces
src/core/               CHIP-8 machine, profiles, loader, scheduler
src/app/                CLI and application composition root
src/platform/           SDL2 boundary
src/bytepong/           Typed BytePong source and address fixups
tools/                  BytePong ROM generator executable
roms/bytepong.ch8       Reproducible bundled ROM
tests/                  Headless, SDL integration, and bytecode fuzz tests
docs/                   Design, spec, testing, verification, portfolio notes, ADRs
scripts/                Idempotent quality and reproduction automation
.github/                CI/release workflows, maintenance policy, and contribution templates
```

## Limitations

- The target is standard 64×32 CHIP-8; Super-CHIP/XO-CHIP instructions, scrolling, and
  high-resolution modes are intentionally rejected.
- `FX0A` accepts a currently held key instead of requiring a release/re-press edge.
- The buzzer is a deliberately simple square wave, not sampled audio.
- The macOS app bundle is a local development artifact; code signing, notarization, and an
  embedded SDL framework require a separate distribution pipeline and credentials.
- CHIP-8 has no file header, so loader-level “malformed” validation can identify empty,
  missing, unreadable, or oversized files; unsupported instruction encodings are reported
  when execution reaches them.
- Exact local QA observations and unavailable-tool limitations are recorded in
  `docs/VERIFICATION.md`; CI is defined but is not claimed as a hosted run.

## Skills demonstrated

This repository demonstrates instruction decoding, bit-level arithmetic, explicit state
invariants, quirk-driven compatibility, deterministic testing, diagnostic tooling, RAII
around C APIs, real-time scheduling, reproducible binary generation, dependency pinning,
sanitizers, coverage-guided fuzzing, static analysis, cross-platform CI design,
immutable automation dependencies, reproducible release packaging, artifact checksums,
documentation, and reviewable Git history. BytePong additionally demonstrates compact game
AI and flicker-free incremental rendering within the constraints of a one-bit virtual
framebuffer.

ByteChip8 is available under the [MIT License](LICENSE). See the
[contribution guide](CONTRIBUTING.md), [security policy](SECURITY.md), and
[GitHub publication guide](docs/GITHUB.md). Dependency licenses and specification references
are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
