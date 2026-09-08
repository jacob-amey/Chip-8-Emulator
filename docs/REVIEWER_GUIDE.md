# Reviewer guide

This page is the fastest way to evaluate ByteChip8 as an internship portfolio project.
The full build takes a few minutes; the source tour below takes about two.

## Two-minute source tour

1. Start with `include/chip8/chip8.hpp` and `src/core/chip8.cpp` for the machine boundary,
   guarded state transitions, opcode dispatch, and quirk-controlled behavior.
2. Open `include/chip8/disassembler.hpp` and `src/core/disassembler.cpp` for a pure diagnostic
   API whose support classification is checked against execution across every 16-bit value.
3. Read `src/core/scheduler.cpp` to see CPU work and 60 Hz timer ticks separated without
   putting a clock or sleep inside the emulator.
4. Compare `src/platform/sdl_platform.cpp` with `src/app/main.cpp`: SDL owns host resources,
   while the composition root owns the loop and translates elapsed time into core work.
5. Open `src/bytepong/bytepong_program.cpp` for the editable BytePong program, then
   `src/bytepong/rom_builder.cpp` for its focused label/fixup machinery.
6. Sample `tests/opcode_tests.cpp`, `tests/disassembler_tests.cpp`, and
   `tests/bytepong_tests.cpp`
   for table stakes, compatibility deltas, and an end-to-end deterministic game test.
7. Inspect `tests/fuzz/chip8_fuzz.cpp` for the sanitizer-backed boundary around arbitrary
   bytecode and `tests/fuzz/fuzz_standalone_main.cpp` for its deterministic local fallback.
8. Review `.github/workflows/ci.yml`, `.github/workflows/release.yml`, and
   `scripts/check_repository.sh` for cross-platform verification, least-privilege packaging,
   and immutable automation dependencies.

The component relationships and ownership model are diagrammed in
[`ARCHITECTURE.md`](ARCHITECTURE.md), while [`CHIP8_SPEC.md`](CHIP8_SPEC.md) is the precise
behavioral contract.

## Fast evidence commands

After following the README build instructions:

```sh
./build/debug/bytechip8 --version
./build/debug/bytechip8 --disassemble | head -20
ctest --test-dir build/debug --output-on-failure
scripts/reproduce_bytepong.sh
scripts/coverage.sh
scripts/fuzz.sh
```

The coverage command rebuilds only the portable production code with LLVM instrumentation
and enforces a 90% line floor. `scripts/verify.sh` runs the broader pre-commit gate, and
`scripts/verify_clean_checkout.sh` proves the committed tree can build, test, reproduce the
ROM, and package from a local clone without relying on untracked files.

## Decisions worth discussing

- **Compatibility profiles instead of folklore:** four historical ambiguities are named,
  immutable, documented, and tested in both directions.
- **Deterministic boundaries:** random bytes, timer ticks, and elapsed time are controllable,
  keeping opcode and scheduling tests independent of real sleeps.
- **Small platform surface:** SDL never enters the public core API, so most behavior runs
  headlessly and remains portable.
- **Inspectable execution:** the same profile-aware mnemonic formatter drives static listings
  and stateful traces, while exhaustive classification testing guards decoder consistency.
- **Fuzz invalid programs safely:** expected decode failures remain typed outcomes while
  sanitizer findings and unexpected exceptions are still hard failures.
- **Original executable artifact:** BytePong is readable typed source, a byte-reproducible
  ROM, a gameplay fixture, and a demonstration of input, drawing, collisions, timers, and
  sound.
- **Game behavior stays in the game:** persistent XOR updates eliminate full-frame flashing,
  while a deterministic CPU opponent runs entirely as CHIP-8 instructions rather than host
  shortcuts.
- **Honest release evidence:** `VERIFICATION.md` records exact local results and limitations;
  it does not turn a configured CI workflow into a claimed hosted run.
- **Public-repository discipline:** commit-pinned actions, grouped dependency updates,
  structured contribution paths, and checksum-producing releases make maintenance visible.

## Suggested interview demo

Start with a 20-line BytePong disassembly, then launch the game and explain that `1`/`Q`
moves the left paddle while the right paddle is autonomous. Point out the top-centered scores,
full-height divider, compact HUD, and stable court. Pause, mute, toggle fullscreen, and reset.
Finish with the framebuffer-layout test, exhaustive decoder test, and ROM reproduction check.
This connects diagnostic tooling, visible behavior, core design, and verification in under
five minutes.
