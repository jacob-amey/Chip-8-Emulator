# Verification record

- Date: 2026-08-30 (America/New_York)
- Source of truth: local macOS run
- Repository version under test: fuzzing-and-portability polish candidate, followed by
  post-commit checks

## Environment

| Item | Observed value |
| --- | --- |
| Hardware architecture | Apple arm64 |
| Operating system | macOS 26.6.2 (25G83) |
| Compiler | Apple Clang 21.0.0 (`clang-2100.1.1.101`) |
| C++ mode | ISO C++20 |
| CMake | 4.3.4 project-local official universal archive |
| SDL | Homebrew SDL2 2.32.10, discovered through its CMake package |
| clang-format | 21.1.8 project-local Python wheel |
| Coverage tools | Apple LLVM `llvm-cov` and `llvm-profdata` 21.0.0 |
| Static analyzer | Apple Clang 21.0.0 path-sensitive analyzer |
| Git | 2.52.0 |

The project requires CMake 3.25, but the final local run used 4.3.4 because no global CMake
was installed. The downloaded archive's published SHA-256 manifest verified successfully.

## Automated gate

`scripts/verify.sh` completed successfully from the repository root. It removed and rebuilt
each named verification directory before configuring it; sanitizers and coverage were not
skipped. The gate also rebuilt and exercised the fuzz target.

| Configuration/check | Actual outcome |
| --- | --- |
| Debug configure/build, warnings as errors | Passed; CLI and native app targets built |
| Debug CTest | 6/6 passed |
| Release configure/build, warnings as errors | Passed; CLI and native app targets built |
| Release CTest | 6/6 passed |
| Debug ASan + UBSan build | Passed |
| ASan + UBSan CTest | 6/6 passed; no sanitizer diagnostics |
| Headless core/CLI harness | 45/45 named cases passed |
| SDL platform harness | 3/3 named cases passed with dummy drivers |
| Process integration | CLI and native-bundle BytePong capture/exit checks passed |
| Production source coverage | 93.26% lines; 90% floor passed |
| Core execution coverage | `chip8.cpp`: 96.59% lines, 94.81% branches |
| clang-format 21.1.8 | Passed with `--dry-run --Werror` |
| Apple Clang static analyzer | Passed across all production and tool `.cpp` files |
| Bounded fuzz gate | 20,000 deterministic inputs passed under ASan + UBSan |
| BytePong reproduction | Passed in Debug, Release, sanitizer, and coverage builds |
| `git diff --check` | Passed |

Before the full gate, the same fuzz boundary completed a focused 100,000-input run with no
sanitizer diagnostics, unexpected exceptions, hangs, or crashes. Both runs exercised every
input under the CHIP-48 and COSMAC VIP profiles.

The full production coverage summary also reported 92.52% regions, 95.16% functions, and
85.66% branches. Tests, development tools, system headers, and downloaded dependencies are
excluded from that measurement.

`clang-tidy` was not installed, and no global package installation was performed. The Apple
Clang analyzer was used as the available static-analysis equivalent, including both fuzz
sources. The committed `.clang-tidy` policy and CI compile database remain available for
environments that provide clang-tidy.

Apple Command Line Tools did not include the libFuzzer runtime archive, and Homebrew LLVM
was not installed. Local fuzz verification therefore used the documented deterministic
mutation driver around the same entry point, with ASan and UBSan still enabled. Linux CI is
configured to install compiler-rt and require libFuzzer; that coverage-guided job and the new
Windows/MSVC core job were reviewed locally but are not claimed as hosted or local Windows
runs.

## BytePong evidence

- Generated/tracked ROM size: 246 bytes
- ROM SHA-256: `6f9cc791e840fda5a694a9479120c29897ea06080e1066638d588105efe68c24`
- Gameplay screenshot: `docs/assets/bytepong-gameplay.png`, 768×384 RGBA PNG
- Screenshot SHA-256: `c69a83138c28538ba872d973f508b2d799fc6ab5510548393e2b5cca8dae5c9d`

The committed screenshot was captured from the actual SDL renderer after 8,000 instructions
of the generated ROM. It visibly records a 1–0 score, proving gameplay state progressed
beyond the initial frame. The smoke test also observed changing frame hashes, delay-timer
use, sound-timer use, scoring, keypad-driven paddle movement, and reset behavior.

## Native app, install, and package evidence

CMake produced `ByteChip8.app` alongside the command-line executable. Its generated
`Info.plist` passed `plutil -lint`, its embedded `Contents/Resources/bytepong.ch8` matched the
tracked ROM byte for byte, and installation into an isolated prefix preserved the bundle,
CLI, shared-data ROM, license, notices, README, and documentation.

The Release CLI found the installed shared-data ROM, ran through SDL's dummy drivers,
captured a frame, and exited cleanly. CPack generated `ByteChip8-1.0.0-Darwin.zip`; packages
remain ignored build artifacts rather than committed binaries. The bundle is intentionally
unsigned and not notarized and uses the documented SDL2 shared runtime.

## Visible desktop QA

Computer-assisted UI inspection successfully launched the actual Release `ByteChip8.app`.
The visible native window title read `ByteChip8 - BytePong | RUNNING | 700 Hz | AUDIO`, and
the observed window showed BytePong's crisp dark canvas and mint paddles. This demonstrates
that Finder-style bundle startup, embedded-ROM discovery, native SDL window creation, and
visible rendering work on the local Mac.

The Mac locked before the remaining interactive sequence could be completed. Consequently,
this record does **not** claim direct visible or audible confirmation of paddle movement,
pause/resume, reset, mute, fullscreen/windowed transitions, resize behavior, hardware audio,
or interactive close. Their automated boundary equivalents did pass: SDL recognized the
complete runtime command set, mapped host keys to the virtual keypad, exercised BytePong
input/reset/sound-timer behavior, rendered authentic captures, and exited cleanly. A developer
can complete the remaining observation in under two minutes using the checklist in
`TESTING.md`.

## Repository independence and hygiene

The final committed tree is checked with `scripts/verify_clean_checkout.sh`, which clones the
repository locally without hardlinks, performs a fresh strict Release build and 6/6 CTest
run, compares the generated ROM, and creates the ZIP package. Its post-commit result is also
reported in the final handoff.

Post-commit outcome: passed. The clone built both frontends from tracked files, all 6 CTest
entries passed, BytePong matched byte for byte, and CPack generated the Darwin ZIP.

Before commit, the source tree was scanned for secrets, private keys, machine-specific build
paths, unfinished-work markers, debug output, crash artifacts, and non-allowlisted binaries.
Build, package, local-tool, and temporary directories are covered by `.gitignore`. The only
intentional binary source artifacts are the 246-byte original ROM and genuine gameplay PNG.
