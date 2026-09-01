# ADR 0004: Generate BytePong with a focused typed builder

- Status: Accepted
- Date: 2026-08-30

## Context

The bundled game must be editable and reproducible. Hand-editing a binary is opaque, while
building a general assembler adds a parser, language, and maintenance burden unrelated to
the emulator's main purpose.

## Decision

Represent BytePong as C++ calls that name instruction intent. A small builder emits opcodes,
data, labels, and 12-bit address fixups. Track the generated ROM (currently 539 bytes) and
byte-compare it in tests and verification.

## Consequences

The source shares compiler type checking and is easy to step through. It is intentionally
not suitable as a reusable assembler; a substantially larger game might justify one.
