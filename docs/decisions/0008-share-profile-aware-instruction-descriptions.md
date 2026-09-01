# ADR 0008: Share profile-aware instruction descriptions across diagnostics

- Status: Accepted
- Date: 2026-08-31

## Context

The original optional trace exposed addresses, raw opcodes, and selected registers, but a
reviewer still had to decode each instruction manually. External disassemblers may assume a
different shift, offset-jump, load/store, or sprite-edge convention. A full interactive
debugger would add a substantial UI and state-control surface before the project needed it.

CHIP-8 binaries also mix code and sprite bytes without a file header or symbol table, so a
static tool cannot honestly claim that every decoded pair is reachable executable code.

## Options considered

1. Keep raw traces and direct users to an external disassembler. This makes debugging depend
   on another tool's compatibility assumptions.
2. Build an interactive debugger with breakpoints, memory editing, and register views. This
   offers more power but materially expands the frontend and test scope.
3. Add a pure instruction-description API, reuse it for a linear listing and live traces,
   and expose unsupported/data bytes without hiding them.

## Decision

Use option 3. `describe_instruction` takes an opcode and explicit compatibility profile.
`disassemble_rom` adds addresses and source bytes, preserving unsupported pairs as `.word`
and a final unpaired byte as `.byte`. The application validates and loads the ROM normally,
then `--disassemble` exits before constructing the SDL platform. Runtime traces use the same
mnemonic source.

The execution decoder remains optimized around direct state transitions rather than
allocating presentation strings. A test executes every one of the 65,536 opcode values and
compares whether the machine and diagnostic decoder recognize it; targeted tests separately
verify exact text and profile differences.

## Consequences

- Reviewers can inspect the bundled or an external ROM with one documented command.
- Trace output connects virtual-machine state to readable instruction intent.
- Normal execution performs no additional formatting or allocation when tracing is disabled.
- Linear output may describe embedded sprite data as instructions; the CLI and docs state
  this limitation explicitly rather than attempting unreliable control-flow inference.
- Future breakpoint or register-inspection features can build on the same pure description
  API without coupling SDL to the emulator core.
