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

The 45 core/CLI cases cover:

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
- BytePong display animation, keypad response, reset, loading, and sustained execution
- CLI defaults, all options, invalid values, and help content
- Release-version output without starting SDL

Three SDL platform cases cover runtime command keys, host-to-hex keypad translation, integer
renderer startup, rendering, and a real BMP capture. Three additional CTest process checks
run `--help`, run `--version`, and launch BytePong through SDL until a deterministic capture
and clean exit. On macOS, a fourth process check launches the executable inside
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
scripts/static_analysis.sh
scripts/reproduce_bytepong.sh
```

LLVM source coverage:

```sh
scripts/coverage.sh
scripts/coverage.sh --html
```

Coverage uses Clang's source-based instrumentation, excludes tests, tools, system headers,
and downloaded dependencies, and measures the portable production libraries through the
45-case core/CLI executable. The gate requires at least 90% production line coverage. The
SDL frontend remains covered by dedicated integration and process tests because UI and audio
backend error paths are more meaningfully tested at their platform boundary.

`scripts/verify.sh` performs fresh Debug, Release, and sanitizer builds, runs every CTest
entry (six locally on macOS), invokes formatting and the locally available Clang static
analyzer, compares each generated ROM, enforces the coverage floor, and runs
`git diff --check`. Set
`CHIP8_SKIP_SANITIZERS=1` or `CHIP8_SKIP_COVERAGE=1` only when documenting a genuinely
unavailable tool on a development machine; the final local release gate does not skip them.

Once a candidate is committed and the working tree is clean, run:

```sh
scripts/verify_clean_checkout.sh
```

That script clones the local repository without hardlinks into an ignored directory, performs
a strict Release build and complete CTest run, byte-compares BytePong, and creates the ZIP
package. It specifically catches accidental dependencies on ignored or untracked files.

## Manual QA checklist

1. Launch without a ROM and confirm BytePong renders with sharp pixels.
2. Move the left paddle with `1`/`Q` and right paddle with `4`/`R`.
3. Confirm ball/paddle collision, scoring, reset with `X`, and an audio pulse.
4. Toggle pause, runtime ROM reset, mute, fullscreen, and return to windowed mode.
5. Resize and confirm only whole logical pixels are displayed.
6. Capture with `F12`, then exit with `Escape` and confirm normal status.
7. Exercise missing, empty, and oversized ROM error paths.

Actual results and any unavailable-tool limitations belong in `VERIFICATION.md`, not in this
strategy document.
