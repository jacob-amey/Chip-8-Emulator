# ADR 0001: Keep the emulation core platform-independent

- Status: Accepted
- Date: 2026-08-30

## Context

Instruction correctness, timers, random behavior, and display state must be testable without
a window, audio device, or real-time delays.

## Decision

The core exposes `step`, explicit `tick_timers`, key-state updates, read-only state views,
and injected callbacks for randomness and tracing. SDL is confined to a separate library.

## Consequences

Headless tests are fast and deterministic, and another platform frontend could reuse the
core. The application must explicitly coordinate elapsed time and render state, which is a
small amount of composition code but makes ownership unambiguous.
