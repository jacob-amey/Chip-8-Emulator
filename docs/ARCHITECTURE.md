# Architecture

## Design goals

ByteChip8 separates deterministic emulation from host side effects. A test can execute the
same ROM, random sequence, input sequence, and timer ticks without initializing SDL or
sleeping. The desktop application remains a small composition root rather than becoming a
second emulator implementation.

```mermaid
flowchart LR
    CLI[CLI parser] --> APP[Application loop]
    FILE[ROM loader] --> APP
    APP -->|inspect mode| DISASM[Pure disassembler]
    APP --> CORE[CHIP-8 core]
    APP --> SCHED[Scheduler]
    APP --> SDL[SDL platform]
    SCHED -->|CPU cycles| CORE
    SCHED -->|60 Hz ticks| CORE
    SDL -->|key state| CORE
    CORE -->|64x32 pixels| SDL
    CORE -->|sound timer| SDL
    CORE -.->|trace entry| APP
    SOURCE[Typed BytePong source] --> BUILDER[ROM builder]
    BUILDER --> ROM[bytepong.ch8]
    ROM --> BUNDLE[macOS app resources]
    ROM --> FILE
    TESTS[Headless tests] --> CORE
    TESTS --> SCHED
    TESTS --> BUILDER
    FUZZ[Bounded fuzz boundary] --> CORE
```

## Component boundaries

### Machine core

`chip8::Chip8` owns the 4 KB memory array, registers, stack, keys, framebuffer, timers,
program counter, index register, PRNG, and quirk configuration. `step()` is one atomic
fetch/decode/execute operation. It either completes or throws an `ExecutionError` before
performing an invalid host-memory access.

The public API intentionally offers read-only state views. Tests arrange behavior through
ROM instructions—the same path production uses—instead of mutating internals. Random bytes
are seedable and can be replaced with a callback. Tracing is an optional callback invoked
before execution and is absent from the hot path when disabled.

### Disassembly and tracing

`describe_instruction` is a pure core operation that translates one opcode into canonical
CHIP-8 notation. It receives the compatibility profile explicitly, so shift operands,
offset-jump registers, register-transfer index behavior, and sprite edges describe what this
emulator will actually do. The application reuses it for both linear ROM listings and live
trace mnemonics.

`disassemble_rom` preserves source addresses and bytes and handles unsupported words and an
odd trailing byte without executing them. It deliberately does not infer control flow:
CHIP-8 ROMs have no metadata separating instructions from embedded sprite data, and runtime
jumps can be computed from register state. An exhaustive test compares the disassembler's
support classification with a real one-step execution for every possible 16-bit encoding,
which guards the small presentational decoder against drift from the execution decoder.

### ROM loading

`load_rom_file` handles file-system concerns and distinguishes missing paths, non-regular
files, empty files, size errors, open failures, and short reads. `Chip8::load_rom` repeats
the in-memory boundary checks because callers may supply bytes without using the file
loader. Loading resets the machine and copies the program at `0x200`.

### Fuzz boundary

The fuzz target is another headless client of the public core API. It maps each input to a
valid-sized in-memory ROM, deterministic random/key streams, explicit timer ticks, and a
bounded number of `step()` calls under both profiles. Typed `ExecutionError` outcomes are
part of the expected decoder contract; all other exceptions and sanitizer diagnostics
remain failures. The same entry point is linked either to libFuzzer or to a deterministic
mutation driver, so local toolchain availability changes corpus guidance rather than the
system under test.

### Compatibility

Named profiles become a `QuirkConfig` value at construction. Opcode execution reads only
that immutable value; profile-specific branches do not leak into rendering, input, or CLI
code. The four modeled decisions are documented in `CHIP8_SPEC.md` and independently
tested in both directions.

### Scheduling

`Scheduler` converts caller-supplied elapsed nanoseconds into two credits: instructions at
the configured CPU frequency and timer ticks at 60 Hz. Fractional credit is retained to
avoid drift. It neither sleeps nor calls the VM, making irregular-frame behavior directly
testable. The application caps a single host-frame delta at 250 ms to prevent a debugger
pause from causing a long catch-up burst.

### SDL platform

`SdlPlatform` is the only production component that includes SDL headers. It owns the
window and renderer with `unique_ptr` custom deleters, owns the audio device by SDL ID, and
closes resources before the final `SDL_Quit`.

The renderer uses the fixed 64×32 logical canvas, nearest-neighbor scaling, and SDL integer
scaling. Runtime status appears in the window title rather than consuming emulated pixels.
The audio callback reads one atomic enable flag and maintains its own phase; the main
thread never shares VM state with the callback.

### Application composition

`main` owns the loaded ROM bytes, `Chip8`, `Scheduler`, and `SdlPlatform`. Each iteration:

1. Pump SDL events and apply runtime commands.
2. Measure and cap elapsed host time.
3. Ask the scheduler for due CPU and timer work when not paused.
4. Execute instructions, then explicit timer ticks.
5. Derive buzzer state from pause, mute, and the sound timer.
6. Render the current framebuffer and process capture requests.

Reset reloads the retained ROM bytes and clears scheduler credit. Pause also clears credit,
so resume cannot replay time spent paused.

When `--disassemble` is selected, the composition root loads and validates the ROM, prints
the pure-core listing, and exits before constructing `SdlPlatform`. This keeps diagnostic
inspection deterministic and usable in display-less automation while preserving the same
ROM error behavior as normal execution.

On macOS, CMake builds the same composition root twice: a command-line executable for
automation and a Finder-launchable app bundle. The bundle adds packaging, not a second
frontend implementation. Default-ROM discovery checks `Contents/Resources` first, then the
conventional installed share directory, then the generated development path.

## Delivery boundary

Pull-request CI builds Debug and Release application targets on Linux and macOS, tests the
portable core with MSVC, and runs the sanitizer, coverage, formatting, and fuzz gates on
Linux. External actions are commit-pinned and updated by grouped Dependabot pull requests.

The release workflow is deliberately separate from ordinary CI. Manual runs produce temporary
Linux/macOS artifacts; a semantic-version tag matching the CMake project version can publish
the same tested CPack archives and their SHA-256 checksums. Only that tag job receives
`contents: write`, keeping builds and pull requests read-only.

## BytePong ownership and reproducibility

`bytepong_program.cpp` is the editable game source. Its helpers encode named CHIP-8
operations, and `RomBuilder` supplies labels, address fixups, data emission, and validation.
The tool is intentionally not a text parser or general assembler.

BytePong keeps its static court in the CHIP-8 framebuffer and uses XOR drawing to erase and
replace only a moving paddle, ball, or score glyph. The full-screen clear instruction is
reserved for startup and explicit reset, so SDL cannot observe a recurring blank court
between ROM instructions. The court draws a full-height center divider and only two score
glyphs, aligned at the top and centered independently within their respective halves. Keeping
ownership text in the documented controls preserves the scarce 64×32 playfield.
Collision decisions use ball/paddle coordinates before movement, keeping persistent sprite
updates reversible.

The human owns the left paddle. A compact CPU routine inside the ROM compares the ball Y
coordinate with the right paddle center and moves at half the 30 Hz gameplay rate. Keeping
this logic in bytecode avoids a BytePong-specific host API and makes single-player behavior
identical in the desktop application, headless tests, screenshots, and other conforming
CHIP-8 interpreters.

CMake generates `build/.../generated/bytepong.ch8` before the application and tests.
`scripts/reproduce_bytepong.sh` compares that output byte for byte with the tracked
`roms/bytepong.ch8`. The default application path points at the generated build artifact,
so development always exercises the current source.

## Error model

Configuration errors use `CliError`, file validation uses `RomError`, and machine invariant
violations use `ExecutionError`. The composition root catches standard exceptions, prints
one actionable line, and returns nonzero. Expected optional-audio failure produces a warning
and a muted but otherwise functional emulator.
