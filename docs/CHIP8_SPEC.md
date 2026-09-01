# Implemented CHIP-8 specification

## Machine model

- 4,096 bytes of memory; ROMs begin at `0x200` and may occupy at most 3,584 bytes
- Sixteen 8-bit registers `V0`–`VF`; arithmetic and drawing use `VF` as a flag
- 12-bit effective index register `I` and 16-bit storage for the program counter
- Sixteen-entry call stack with explicit overflow and underflow errors
- Independent 8-bit delay and sound timers decremented by the host at 60 Hz
- 64×32 one-bit XOR framebuffer
- Sixteen-key hexadecimal keypad
- Canonical 4×5 hexadecimal font at `0x050`, five bytes per glyph
- Two-byte big-endian instructions

Programs normally execute at an application-configured 700 instructions per second. CPU
frequency does not change the 60 Hz timer rate.

## Opcode table

| Opcode | Behavior |
| --- | --- |
| `0NNN` | Ignore legacy RCA 1802 machine-language call |
| `00E0` | Clear the display |
| `00EE` | Return; error on an empty stack |
| `1NNN` | Jump to `NNN` |
| `2NNN` | Call `NNN`; error when the 16-entry stack is full |
| `3XNN` | Skip next instruction when `VX == NN` |
| `4XNN` | Skip next instruction when `VX != NN` |
| `5XY0` | Skip next instruction when `VX == VY`; other low nibbles are invalid |
| `6XNN` | Set `VX = NN` |
| `7XNN` | Add `NN` to `VX`, wrapping to eight bits; do not change `VF` |
| `8XY0` | Set `VX = VY` |
| `8XY1` | Set `VX = VX OR VY` |
| `8XY2` | Set `VX = VX AND VY` |
| `8XY3` | Set `VX = VX XOR VY` |
| `8XY4` | Add `VY` to `VX`; set `VF` on carry |
| `8XY5` | Subtract `VY` from `VX`; set `VF` when no borrow (`VX >= VY`) |
| `8XY6` | Shift the profile-selected source right into `VX`; old bit 0 to `VF` |
| `8XY7` | Set `VX = VY - VX`; set `VF` when no borrow (`VY >= VX`) |
| `8XYE` | Shift the profile-selected source left into `VX`; old bit 7 to `VF` |
| `9XY0` | Skip next instruction when `VX != VY`; other low nibbles are invalid |
| `ANNN` | Set `I = NNN` |
| `BNNN` | Jump to `NNN` plus the profile-selected register |
| `CXNN` | Set `VX = random_byte AND NN` |
| `DXYN` | XOR an 8×N sprite from `I` at (`VX`,`VY`); set `VF` on erased pixels |
| `EX9E` | Skip when the key named by `VX` is pressed |
| `EXA1` | Skip when the key named by `VX` is not pressed |
| `FX07` | Copy the delay timer to `VX` |
| `FX0A` | Wait at the same PC until a pressed key can be copied to `VX` |
| `FX15` | Set the delay timer from `VX` |
| `FX18` | Set the sound timer from `VX` |
| `FX1E` | Add `VX` to `I`, wrapping the result to 12 bits |
| `FX29` | Point `I` at the low-nibble hexadecimal font glyph for `VX` |
| `FX33` | Store the hundreds, tens, and ones digits of `VX` at `I..I+2` |
| `FX55` | Store `V0..VX` beginning at `I`; profile controls post-increment |
| `FX65` | Load `V0..VX` beginning at `I`; profile controls post-increment |

Unsupported encodings throw `ExecutionError` with the opcode and address. `DXY0` draws zero
rows as standard CHIP-8; it is not interpreted as the Super-CHIP 16×16 form.

## Diagnostic representation

`--disassemble` reads the same validated ROM bytes used for execution and emits one
addressed line per big-endian opcode. Mnemonics follow the table above. The selected profile
is reflected directly in ambiguous instructions—for example, `SHR V1` versus `SHR V1, V2`,
`JP V2, 0x234` versus `JP V0, 0x234`, and `DRW ... ; clip` versus `DRW ... ; wrap`.
Unsupported encodings appear as `.word`; an unpaired final byte appears as `.byte`.

This output is a linear representation, not a claim that every pair of bytes is executable.
Standard CHIP-8 files have no header or code/data map, and games commonly store sprite bytes
beside instructions. Runtime `--trace` uses the same profile-aware mnemonic descriptions but
only for instructions the machine actually reaches.

## Quirk decisions

| Decision | COSMAC VIP (`vip`) | CHIP-48 (`chip48`) |
| --- | --- | --- |
| Shift source | `VY`, result in `VX` | `VX` |
| `FX55`/`FX65` | Increment `I` by `X + 1` | Leave `I` unchanged |
| Offset jump | `NNN + V0` | `NNN + VX`, where X is opcode nibble |
| Sprite overflow | Wrap each coordinate | Clip pixels outside 64×32 |

ByteChip8 does not emulate the VIP's original hardware timing, display interruption, or
RCA 1802 machine-code routines. “VIP” names the four opcode quirks above, not cycle-exact
hardware emulation.

## Safety and edge behavior

- Fetch requires two bytes inside memory; a PC at `0xFFF` is an execution error.
- Sprite, BCD, and register-transfer ranges are checked before access.
- `BNNN` errors if the offset target leaves the 4 KB address space.
- Key-skip instructions error if `VX` is not a valid hexadecimal key.
- Equal subtraction operands set no-borrow `VF = 1`.
- Sprite collision is set when XOR changes an existing 1 pixel to 0.
- Reset clears all transient state and reseeds the configured PRNG.

## References used

- Cowgod, [CHIP-8 Technical Reference v1.0](http://devernay.free.fr/hacks/chip8/C8TECH10.HTM)
- Tobias V. Langhoff, [CHIP-8 extensions and compatibility](https://chip-8.github.io/extensions/)
- Matthew Mikolay, [Mastering CHIP-8](https://github.com/mattmikolay/chip-8/wiki/Mastering-CHIP%E2%80%908)

References informed behavior and terminology; BytePong and all project source were written
for this repository.
