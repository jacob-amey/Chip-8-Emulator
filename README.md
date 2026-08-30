# ByteChip8

ByteChip8 is a modern C++20 CHIP-8 emulator built as a compact systems-programming
portfolio project. It pairs a deterministic, SDL-free emulation core with a narrow SDL2
platform layer and ships with **BytePong**, an original two-player game generated from
human-readable typed source.

![BytePong gameplay captured from the running SDL renderer](docs/assets/bytepong-gameplay.png)

The screenshot above is an actual 768×384 nearest-neighbor capture from the running
application. The score, paddles, ball, and center line were produced by the generated
`bytepong.ch8` ROM through the emulator's normal instruction loop.

## Features

- Complete standard CHIP-8 instruction set and 4 KB memory model
- Platform-independent machine core with no SDL or wall-clock dependencies
- COSMAC VIP and CHIP-48 quirk profiles covering shifts, `FX55`/`FX65`, `BNNN`, and
  sprite edge behavior
- Seedable or injectable random source and independent 60 Hz timers
- Strict ROM validation, stack/memory bounds checks, and actionable errors
- Crisp integer-scaled 64×32 SDL2 rendering in a restrained retro palette
- Responsive hexadecimal keypad input, pause, reset, fullscreen, mute, and clean exit
- Low-overhead optional instruction trace
- Callback-driven 440 Hz buzzer that follows the sound timer
- Original, reproducibly generated two-player BytePong ROM
- 47 named unit/platform cases plus CLI and end-to-end SDL process checks
- Debug, Release, ASan/UBSan, format, static-analysis, and ROM-reproduction automation

## Quick start on macOS

Prerequisites:

- Apple Command Line Tools (`xcode-select --install` if needed)
- CMake 3.25 or newer
- SDL2 2.32.10
- Optional for formatting: clang-format 21.1.8

Homebrew provides the required build tools without modifying this repository:

```sh
brew install cmake sdl2
```

Configure and build with strict first-party warnings:

```sh
cmake -S . -B build/debug \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCHIP8_WARNINGS_AS_ERRORS=ON \
  -DCMAKE_PREFIX_PATH="$(brew --prefix sdl2)"
cmake --build build/debug --parallel
ctest --test-dir build/debug --output-on-failure
```

SDL 2.32.10 is pinned because it is the mature SDL2 maintenance line used for this
project's local verification. If that exact package is not discoverable, CMake downloads
the official source archive and verifies its SHA-256 digest before building it under the
ignored build directory. Use `-DCHIP8_FETCH_SDL=OFF` to require a system package.

## Run

No ROM argument launches BytePong:

```sh
./build/debug/bytechip8
```

Run another ROM, choose a profile, and enable tracing:

```sh
./build/debug/bytechip8 --rom path/to/program.ch8 --profile vip --hz 700 --trace
```

Useful configuration examples:

```sh
./build/debug/bytechip8 --scale 16 --seed 42 --mute
./build/debug/bytechip8 --help
```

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

BytePong uses `1`/`Q` for the left paddle, `4`/`R` for the right paddle, and `X` to
reset the match and both scores. The first player to any score can continue indefinitely;
scores roll from 9 back to 0.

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
| `chip8_core` | State, fetch/decode/execute, profiles, ROM file validation, scheduler |
| `chip8_cli` | Validated command-line options and help text |
| `chip8_sdl` | Window, integer renderer, input mapping, buzzer, timing sleep, capture |
| `chip8_bytepong` | Focused label fixups and typed BytePong program source |
| `bytechip8` | Ownership and application loop only |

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
analysis, tests, and reproduction):

```sh
scripts/verify.sh
```

Create a versioned ZIP install image after a Release build:

```sh
cmake --build build/release --target package
```

The binary package contains the executable, BytePong ROM, README, license, notices, and
documentation. It expects an SDL2 2.32.10-compatible shared runtime on the destination;
building a signed, self-contained application bundle is outside this repository's scope.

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
src/bytepong/           Typed BytePong source and label fixups
tools/                  BytePong ROM generator executable
roms/bytepong.ch8       Reproducible bundled ROM
tests/                  Headless and SDL integration tests
docs/                   Design, spec, testing, verification, portfolio notes, ADRs
scripts/                Idempotent quality and reproduction automation
.github/workflows/      Linux/macOS CI
```

## Limitations

- The target is standard 64×32 CHIP-8; Super-CHIP/XO-CHIP instructions, scrolling, and
  high-resolution modes are intentionally rejected.
- `FX0A` accepts a currently held key instead of requiring a release/re-press edge.
- The buzzer is a deliberately simple square wave, not sampled audio.
- CHIP-8 has no file header, so loader-level “malformed” validation can identify empty,
  missing, unreadable, or oversized files; unsupported instruction encodings are reported
  when execution reaches them.
- Local SDL gameplay verification used the dummy video/audio backends because the Codex host
  could not connect subprocesses to the visible macOS desktop. Exact manual-QA limitations
  are recorded in `docs/VERIFICATION.md`; CI is defined but is not claimed as a local run.

## Skills demonstrated

This repository demonstrates instruction decoding, bit-level arithmetic, explicit state
invariants, quirk-driven compatibility, deterministic testing, RAII around C APIs,
real-time scheduling, reproducible binary generation, dependency pinning, sanitizers,
static analysis, CI design, documentation, and reviewable Git history.

ByteChip8 is available under the [MIT License](LICENSE). Dependency licenses and
specification references are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
