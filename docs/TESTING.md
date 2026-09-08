# Testing strategy

## Principles

Tests execute small ROM fragments through the public fetch/decode/execute path. They do not
reach into mutable machine internals, depend on wall-clock sleeps, or require a visible
desktop. Timer progress is explicit, random bytes are injected or deterministically seeded,
and SDL tests use its dummy video/audio drivers.

The in-project harness is deliberately small: static test registration, fail-fast checks per
case, exception-type assertions, readable names, and a summary count. It avoids adding a
large dependency while still returning standard process status to CTest.

## Coverage focus

The 52 core/CLI cases cover:

- Reset state, font placement, ROM replacement, and file/in-memory boundaries
- Every standard opcode family and invalid low-nibble forms
- Carry, both borrow directions, equal-operand flags, wraparound, and shifts
- Calls, returns, stack overflow, stack underflow, jumps, and all skip families
- Index arithmetic, font lookup, BCD, and inclusive register-memory transfers
- XOR drawing, collision, clipping, and wrapping
- Pressed/not-pressed skips, invalid key values, and wait-for-key stalling
- Delay/sound timers and CPU/timer scheduling independence
- Injected and identically seeded random streams
- All four compatibility differences in both profiles
- Trace state and invalid fetch/memory behavior
- ROM builder label validation, deterministic output, and tracked-ROM equality
- BytePong display animation, persistent-court stability between individual instructions,
  full-height divider, top-centered score placement, an otherwise empty HUD band, autonomous
  CPU movement, keypad response, reset, loading, and sustained execution
- CLI defaults, all options, invalid values, and help content
- Release-version output without starting SDL
- Canonical disassembly for every opcode family, profile-specific mnemonic differences,
  unsupported words, trailing bytes, address bounds, and formatted output
- Exhaustive agreement between disassembly support classification and actual one-step
  execution for all 65,536 possible opcode values

Three SDL platform cases cover runtime command keys, host-to-hex keypad translation, integer
renderer startup, rendering, and a real BMP capture. Four additional CTest process checks
run `--help`, run `--version`, inspect BytePong through `--disassemble`, and launch BytePong
through SDL until a deterministic capture and clean exit. On macOS, a fifth process check
launches the executable inside
`ByteChip8.app` and proves its embedded ROM can render and exit independently of the source
tree.

## Commands

Normal build and suite:

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug \
  -DCHIP8_WARNINGS_AS_ERRORS=ON
cmake --build build/debug --parallel
ctest --test-dir build/debug --output-on-failure
```

Focused harness output:

```sh
./build/debug/chip8_tests
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/debug/chip8_sdl_tests
```

Sanitizers:

```sh
cmake -S . -B build/sanitize -DCMAKE_BUILD_TYPE=Debug \
  -DCHIP8_WARNINGS_AS_ERRORS=ON -DCHIP8_ENABLE_SANITIZERS=ON
cmake --build build/sanitize --parallel
ctest --test-dir build/sanitize --output-on-failure
```

Formatting, analyzer, and ROM reproduction:

```sh
scripts/check_format.sh --check
scripts/check_repository.sh
scripts/static_analysis.sh
scripts/reproduce_bytepong.sh
```

LLVM source coverage:

```sh
scripts/coverage.sh
scripts/coverage.sh --html
```

Bounded bytecode fuzzing:

```sh
scripts/fuzz.sh
CHIP8_FUZZ_RUNS=100000 scripts/fuzz.sh
```

The fuzz entry point accepts any non-empty ROM that fits CHIP-8 program memory, loads it
through the public API, and executes a bounded instruction budget under both compatibility
profiles. Input bytes deterministically drive random instructions and periodic keypad
states; timers also advance explicitly. `ExecutionError` is an expected result for invalid
or unsupported bytecode, while any other exception, sanitizer diagnostic, hang, or memory
safety failure remains a crash for the engine to report.

On Clang installations with the libFuzzer runtime, `scripts/fuzz.sh` uses the real
coverage-guided engine and seeds its corpus with BytePong. Apple Command Line Tools can omit
that runtime; in that environment the script reports the limitation and uses a fixed-seed
mutation driver around the identical fuzz entry point. Linux CI installs compiler-rt and
requires the real libFuzzer engine, so the fallback cannot silently replace coverage-guided
fuzzing there. `cmake --preset fuzz`, followed by the matching build and test presets,
offers a portable deterministic smoke configuration.

Coverage uses Clang's source-based instrumentation, excludes tests, tools, system headers,
and downloaded dependencies, and measures the portable production libraries through the
52-case core/CLI executable. The gate requires at least 90% production line coverage. The
SDL frontend remains covered by dedicated integration and process tests because UI and audio
backend error paths are more meaningfully tested at their platform boundary.

`scripts/verify.sh` performs fresh Debug, Release, and sanitizer builds, runs every CTest
entry (seven locally on macOS), invokes formatting and the locally available Clang static
analyzer, compares each generated ROM, enforces the coverage floor, and runs
`git diff --check`. It also verifies required public repository files, release-version
metadata, and immutable GitHub Action pins, then runs 20,000 fuzz inputs by default. Set
`CHIP8_SKIP_SANITIZERS=1`, `CHIP8_SKIP_COVERAGE=1`, or `CHIP8_SKIP_FUZZING=1` only when
documenting a genuinely unavailable tool on a development machine; the final local release
gate does not skip them.

Once a candidate is committed and the working tree is clean, run:

```sh
scripts/verify_clean_checkout.sh
```

That script clones the local repository without hardlinks into an ignored directory, performs
a strict Release build and complete CTest run, byte-compares BytePong, and creates the ZIP
package. It specifically catches accidental dependencies on ignored or untracked files.

## Manual QA checklist

1. Launch without a ROM and confirm BytePong renders with sharp, non-strobing pixels, a
   full-height divider, top-centered side scores, and no labels obstructing the field.
2. Move the left player paddle with `1`/`Q` and confirm the right CPU paddle tracks the ball
   by itself.
3. Confirm ball/paddle collision, player and CPU scoring, reset with `X`, and an audio pulse.
4. Toggle pause, runtime ROM reset, mute, fullscreen, and return to windowed mode.
5. Resize and confirm only whole logical pixels are displayed.
6. Capture with `F12`, then exit with `Escape` and confirm normal status.
7. Exercise missing, empty, and oversized ROM error paths.

Actual results and any unavailable-tool limitations belong in `VERIFICATION.md`, not in this
strategy document.
