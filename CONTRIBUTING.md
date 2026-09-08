# Contributing

## Development setup

Follow the README's macOS instructions or allow CMake to fetch pinned SDL2. Keep all build
products under `build/` or another ignored `build*` directory.

## Change workflow

1. Make one coherent behavior change.
2. Add or update a descriptive test that exercises the public path.
3. Run the narrow relevant test binary while iterating.
4. Run `scripts/check_format.sh --write`, then `scripts/verify.sh` before proposing a commit.
5. Keep production line coverage at or above the enforced 90% floor; add behavior-focused
   tests rather than tests written only to visit lines.
6. Update the specification, ADRs, README, or changelog when behavior changes.
7. Once the candidate is committed, run `scripts/verify_clean_checkout.sh` before release.

Do not weaken diagnostics or tests to make a change pass. New public interfaces require
Doxygen documentation, and non-obvious compatibility or timing decisions require rationale.
Use the structured issue forms for defects and proposals, and complete the pull-request
template with exact verification evidence. Report security-sensitive behavior through the
private process in `SECURITY.md`, not a public reproduction.

## Code style

- C++20, four-space indentation, 100-column target
- RAII and explicit ownership; no raw owning pointers
- Fixed-width types for machine state
- Const-correct, narrow interfaces and no global mutable state
- Comments explain constraints and decisions, not syntax
- Conventional Commit subjects in imperative mood

Run formatting with the verified clang-format 21.1.8 policy:

```sh
scripts/check_format.sh --write
scripts/check_format.sh --check
```

Generate coverage details with `scripts/coverage.sh --html`. The report is written under the
ignored `build/coverage/` directory and must not be committed.

Exercise the bytecode boundary with `scripts/fuzz.sh`. Increase `CHIP8_FUZZ_RUNS` before a
release or after changes to fetch/decode/execute, ROM loading, quirks, timers, input, or
randomness. A minimized reproducer belongs in a descriptive regression test before fixing
the defect; do not merely suppress the crashing input.

## Adding an opcode or profile

Standard CHIP-8 is complete. Extensions must be introduced as an explicit machine mode,
documented in `docs/CHIP8_SPEC.md`, and tested for valid behavior, invalid encodings,
boundaries, and interaction with existing profiles. Do not silently change a named profile.
Update `describe_instruction` with execution changes; the exhaustive disassembler test must
continue to agree with the machine for all 65,536 opcode encodings.

## BytePong changes

Edit `src/bytepong/bytepong_program.cpp`, rebuild, and then deliberately refresh the tracked
ROM only after reviewing the generated difference:

```sh
cmake --build build/debug --target bytepong_rom
cp build/debug/generated/bytepong.ch8 roms/bytepong.ch8
scripts/reproduce_bytepong.sh
```

Binary changes must accompany readable source and test updates.
BytePong changes must also preserve the instruction-by-instruction stable-court regression
and the headless CPU-opponent behavior test.
