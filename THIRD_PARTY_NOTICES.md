# Third-party notices and references

ByteChip8's first-party source and original BytePong game are MIT licensed. No third-party
source or ROM is committed into the repository. CMake can download SDL into an ignored build
directory when an exact system package is unavailable.

## SDL 2.32.10

- Project: Simple DirectMedia Layer
- Version: 2.32.10, pinned by release URL and SHA-256 in `CMakeLists.txt`
- Upstream: <https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10>
- License: zlib License

Copyright (C) 1997-2025 Sam Lantinga <slouken@libsdl.org>

This software is provided 'as-is', without any express or implied warranty. In no event will
the authors be held liable for any damages arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial
applications, and to alter it and redistribute it freely, subject to the following
restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote
   the original software. If you use this software in a product, an acknowledgment in the
   product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as
   being the original software.
3. This notice may not be removed or altered from any source distribution.

## Development and CI tools

These tools are not linked into or redistributed with ByteChip8:

- CMake 4.3.4 was the local verification executable; CMake is BSD-3-Clause licensed.
- clang-format 21.1.8 was the pinned formatting executable; LLVM is Apache-2.0 with LLVM
  Exceptions.
- LLVM `llvm-cov` and `llvm-profdata` provide source-based coverage reports and are not
  runtime dependencies.
- LLVM libFuzzer, licensed under Apache-2.0 with LLVM Exceptions, is used by the Linux CI
  fuzz build but is not shipped with ByteChip8. A first-party deterministic driver exercises
  the same target when the compiler runtime is unavailable locally.
- GitHub Actions uses `actions/checkout` 4.4.0, `actions/upload-artifact` 4.6.2, and
  `actions/download-artifact` 4.3.0, each pinned to an immutable commit and distributed under
  the MIT License. Dependabot proposes updates to these workflow-only dependencies.
- Apple Clang 21.0.0 supplied compilation and path-sensitive static analysis locally.

## CHIP-8 references

- Cowgod, [CHIP-8 Technical Reference](http://devernay.free.fr/hacks/chip8/C8TECH10.HTM)
- Tobias V. Langhoff, [CHIP-8 extensions and compatibility](https://chip-8.github.io/extensions/)
- Matthew Mikolay, [Mastering CHIP-8](https://github.com/mattmikolay/chip-8/wiki/Mastering-CHIP%E2%80%908)

These references describe machine behavior. No reference ROM, game code, artwork, audio, or
test binary was copied into ByteChip8.
