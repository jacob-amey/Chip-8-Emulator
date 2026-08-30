# ADR 0003: Model interpreter quirks as named profiles

- Status: Accepted
- Date: 2026-08-30

## Context

Historical interpreters disagree about shift sources, index mutation after register
transfers, offset jumps, and sprite edges. A single silent choice breaks legitimate ROMs.

## Decision

Offer `vip` and `chip48` profiles that map to an immutable four-boolean `QuirkConfig`.
Default to CHIP-48 and document every choice in the CLI, README, and specification.

## Consequences

Behavior is predictable, testable, and extensible. The profile names do not imply
cycle-accurate emulation beyond their documented opcode decisions.
