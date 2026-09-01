# ADR 0007: Keep stable rendering and the CPU opponent inside BytePong

- Status: Accepted
- Date: 2026-08-31

## Context

BytePong originally cleared and rebuilt the full CHIP-8 framebuffer every loop. Since the
host may render between any two virtual instructions, the valid intermediate blank state
appeared as display strobe. The game also required a second human for every match.

## Options considered

1. Add display double buffering and a BytePong-specific CPU controller to the emulator host.
   This could mask the symptoms but would change generic emulator semantics and couple the
   application to one bundled ROM.
2. Keep the court persistent, update sprites with CHIP-8 XOR drawing, and implement the CPU
   controller in the ROM. This uses only standard instructions and remains deterministic.
3. Reduce rendering frequency. This makes the artifact timing-dependent and cannot guarantee
   that a full-frame clear is never presented.

## Decision

Use option 2. BytePong clears only during initialization or explicit reset. Paddles, the
ball, and score glyphs erase their old pixels with XOR and immediately draw their new state.
Coordinate-based collision checks prevent overlapping persistent sprites. The right paddle
tracks the ball from a ROM routine at half the gameplay update rate so the CPU remains
beatable. The ROM-owned HUD uses a full-height divider and top-centered score glyphs, while
control ownership stays in the help text instead of consuming the 64×32 playfield.

## Consequences

- Ordinary gameplay always retains a meaningful court between individual instructions.
- Player-versus-CPU behavior works in any compatible CHIP-8 interpreter without host hooks.
- Stable-frame and autonomous-opponent behavior can be tested headlessly and deterministically.
- The original stability/CPU change grew the ROM from 246 to 478 bytes. The full-height
  divider brings the compact current ROM to 482 bytes, still far below the 3,584-byte limit.
- The default bundled game no longer offers a second human-controlled paddle.
