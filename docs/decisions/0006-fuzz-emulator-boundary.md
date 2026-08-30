# ADR 0006: Fuzz the public emulator boundary

- Status: Accepted
- Date: 2026-08-30

## Context

CHIP-8 programs are untrusted byte sequences. Unit tests cover every standard opcode family,
but hand-selected cases cannot exhaust combinations of jumps, stack state, key waits,
memory indexes, and quirk profiles. Invalid opcodes and out-of-bounds virtual-machine
operations legitimately produce `ExecutionError`, so treating every exception as a fuzz
failure would generate noise instead of finding host-safety defects.

The locally verified Apple Command Line Tools compiler supplies ASan and UBSan but omits the
libFuzzer runtime archive. Linux CI can install compiler-rt and run the real engine.

## Decision

Expose one `LLVMFuzzerTestOneInput` boundary that loads valid-sized byte arrays through the
public core API and executes a strict instruction budget under both COSMAC VIP and CHIP-48
profiles. Derive random bytes and periodic key states deterministically from the input and
tick timers explicitly. Catch only the typed execution errors defined by the emulator
contract; allow every other failure to reach the fuzz engine and sanitizers.

Link that entry point to libFuzzer with ASan and UBSan when the runtime is available. Also
provide a fixed-seed, bounded mutation driver for compiler installations without libFuzzer.
CI explicitly requests the libFuzzer engine so the fallback cannot conceal a missing CI
dependency.

## Consequences

- The decoder, virtual-memory guards, stack handling, input, timers, randomness, and quirk
  branches receive stateful malformed-program coverage through the production API.
- Runs remain finite and reproducible; BytePong provides a known-valid seed corpus.
- Linux CI gains coverage-guided exploration, while the local fallback is sanitizer-backed
  but not coverage-guided. Documentation and verification must preserve that distinction.
- Interesting crashing inputs should become minimized regression tests before their fixes.
