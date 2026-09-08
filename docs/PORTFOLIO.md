# Portfolio and interview notes

## Thirty-second explanation

ByteChip8 is a C++20 emulator whose deterministic core has no dependency on SDL or real
time. A scheduler independently accounts for CPU work and 60 Hz timers, while a small RAII
SDL boundary handles integer rendering, keypad events, and callback audio. I implemented
the full standard instruction set, modeled historically incompatible behavior as tested
profiles, and wrote an original Pong-style ROM through a reproducible typed builder. The
release gate measures production coverage, exercises sanitizers, and rebuilds from a clean
local clone so the evidence does not depend on my working directory.

## Engineering challenges

### Compatibility is data, not scattered conditionals

CHIP-8 is a family of interpreters rather than one perfectly fixed machine. Shifts,
register transfers, offset jumps, and edge drawing disagree across common implementations.
I made those choices an immutable `QuirkConfig` selected by a named profile. Tests run the
same ROM under both configurations, which makes the delta visible and reviewable.

### Real-time behavior without real-time tests

Sleeping inside the core would couple correctness to a host and make tests flaky. The core
accepts explicit timer ticks, and the scheduler turns elapsed duration into separate CPU and
60 Hz credits. Tests advance synthetic durations, including irregular fractional frames.
The application owns the only clock and caps debugger-induced catch-up.

### C callback ownership in modern C++

SDL exposes raw handles and a callback thread. Window and renderer handles use `unique_ptr`
deleters; the audio device follows SDL's ID lifecycle. The callback sees only a dedicated
state object with an atomic enable flag—not emulator state—so closing audio before object
destruction prevents lifetime races.

### A game ROM that is source, artifact, and test fixture

A binary-only bundled game would be hard to audit and reproduce. A full assembler would
overshadow the emulator. The middle ground is a typed builder with instructions, labels,
fixups, and data blocks. BytePong remains readable C++, generation is deterministic, and CI
byte-compares the build artifact with the committed ROM.

### Debug output that explains real interpreter behavior

A hex-only trace is difficult to use in a code review or debugging session, especially when
the same opcode changes meaning across interpreter profiles. I added a pure, profile-aware
instruction description API and reused it for both static ROM listings and live execution
traces. `--disassemble` validates a ROM through the production loader, prints addresses,
bytes, and mnemonics, then exits before SDL initialization.

Static CHIP-8 disassembly cannot reliably separate code from embedded sprite data, so the
tool deliberately performs a transparent linear sweep and preserves unknown words and odd
trailing bytes as directives. The presentation decoder is kept honest by an exhaustive
test: all 65,536 possible opcode values are compared with a real one-step execution to prove
that both paths agree about which encodings are supported.

### Fixing frame strobe inside a single-buffered virtual machine

The first BytePong loop used `00E0` before redrawing every object. Because a CHIP-8
framebuffer changes immediately after each instruction, the SDL host could correctly present
that temporary blank state and create a full-screen flash. Adding emulator-specific double
buffering would hide game behavior and alter every ROM. BytePong now draws its court once,
then XOR-erases and redraws only the paddle, ball, or score that changes. A regression test
samples the display after every instruction and proves the initialized court never collapses
to an incomplete frame during ordinary play.

The CPU opponent also lives inside the ROM rather than the C++ host. It tracks the ball with
unsigned CHIP-8 register arithmetic and moves every other 30 Hz gameplay tick, making it
responsive but beatable. This preserves the emulator/game boundary and keeps AI behavior
deterministic in headless tests.

The polished court is likewise ROM-owned: a dashed divider spans all 32 rows and score
glyphs sit at the top center of their respective halves. An earlier labeled HUD proved too
expensive on a 64×32 display, so the labels were removed and ownership remains in the
controls. A framebuffer test verifies the intended score and divider pixels—and the absence
of stray HUD pixels—before timer-driven play, giving presentation changes the same
deterministic scrutiny as opcode behavior.

### Packaging without splitting the product

Automation benefits from a normal executable, while a macOS reviewer benefits from a
Finder-launchable app. CMake builds both from the same composition root and target wiring.
The bundle embeds the generated ROM in `Contents/Resources`; the CLI remains available for
tests, explicit ROMs, traces, and screenshots. This improves the demo without creating a
second application implementation.

### Release engineering as tested code

Public-repository automation is part of the product boundary rather than an unreviewed UI
setting. Pull-request jobs use read-only permissions, immutable action commits, concurrency
cancellation, and timeouts. A separate tag workflow rebuilds, tests, reproduces the ROM,
packages Linux and macOS artifacts, and generates checksums before its narrowly scoped publish
job can create a release. A local invariant script checks the version/changelog relationship,
required community files, and action pins during the normal verification gate.

### Quality claims backed by gates

Test count alone can hide unexercised branches. LLVM source-based coverage measures only
first-party production libraries and enforces a 90% line floor. A separate verifier clones
the committed repository without hardlinks, then builds, tests, reproduces BytePong, and
packages it. That catches the common “works because an ignored file exists” failure mode.

## Tradeoffs

- A compact in-project test harness keeps dependency and build surface low. Catch2 or Google
  Test would add richer filtering/reporting if the suite grew substantially.
- The application reports status in the window title, preserving every emulated pixel but
  relying on native window chrome outside fullscreen.
- The macOS bundle is intentionally unsigned and dynamically uses the documented SDL2
  runtime; signing, notarization, and dependency embedding belong in a credentialed release
  pipeline rather than a source-quality demonstration.
- Audio is a square wave controlled by the sound timer. This matches CHIP-8's abstract beep
  while avoiding a mixer or sample asset.
- Standard CHIP-8 is intentionally complete; Super-CHIP and XO-CHIP are deferred instead of
  being partially and misleadingly supported.

## Debugging lessons

- Branch tests must track the pre-incremented PC precisely; descriptive tiny-ROM layouts
  made wrong test expectations obvious.
- Sprite wrap assertions need both coordinates reasoned independently. An off-right pixel
  wraps X while a later row can wrap Y without landing at `(0,0)`.
- Strict conversion warnings surfaced integer-promotion details in opcode construction before
  they could become platform differences.
- The first core-only configuration caught an install rule that assumed the SDL target
  existed, reinforcing that optional component boundaries need their own configuration test.
- A clean-clone verifier exposed the difference between validating source and validating a
  developer's workspace, so repository independence is now an explicit release property.
- A failing instruction-by-instruction framebuffer test localized visible strobe to the game
  ROM's repeated clear instruction, avoiding an unnecessary renderer workaround.

### Fuzzing an emulator without hiding valid failures

Arbitrary bytes are frequently invalid CHIP-8 programs, so a useful fuzz target cannot
treat every interpreter exception as a defect. The boundary deliberately accepts only the
core's typed `ExecutionError`, then lets unexpected exceptions and sanitizer findings crash.
Each input runs under both quirk profiles with deterministic random and keypad streams,
explicit timer progress, and a strict instruction budget. Linux CI uses libFuzzer for
coverage guidance; the local Apple toolchain's missing runtime is handled transparently by a
fixed-seed mutation driver that calls the same entry point rather than by weakening checks.

## Future improvements

- Add Super-CHIP/XO-CHIP as separate machine modes with dedicated conformance ROMs.
- Add save states with a versioned, endian-independent serialization format.
- Extend the current disassembler and mnemonic trace with interactive breakpoints, memory,
  and register inspection.
- Run external public CHIP-8 conformance ROMs while preserving their licenses separately.
- Persist and minimize interesting fuzz corpus inputs as the decoder evolves.
- Sign and notarize macOS artifacts once a credentialed distribution identity is available.
- Bundle platform SDL runtimes if releases need to behave like dependency-free installers.
