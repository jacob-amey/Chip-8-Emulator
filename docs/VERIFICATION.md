# Verification record

- Date: 2026-08-30 (America/New_York)
- Source of truth: local macOS run
- Repository version under test: uncommitted final candidate, followed by post-commit checks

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
| Static analyzer | Apple Clang 21.0.0 path-sensitive analyzer |
| Git | 2.52.0 |

The project requires CMake 3.25, but the final local run used 4.3.4 because no global CMake
was installed. The downloaded archive's published SHA-256 manifest verified successfully.

## Automated gate

`scripts/verify.sh` completed successfully from the repository root. It removed and rebuilt
each named verification directory before configuring it.

| Configuration/check | Actual outcome |
| --- | --- |
| Debug configure/build, warnings as errors | Passed; all first-party targets built |
| Debug CTest | 4/4 passed |
| Release configure/build, warnings as errors | Passed; all first-party targets built |
| Release CTest | 4/4 passed |
| Debug ASan + UBSan build | Passed |
| ASan + UBSan CTest | 4/4 passed; no sanitizer diagnostics |
| Headless core/CLI harness | 44/44 named cases passed |
| SDL platform harness | 3/3 named cases passed with dummy drivers |
| Process integration | `--help` and BytePong SDL launch/capture/exit passed |
| clang-format 21.1.8 | Passed with `--dry-run --Werror` |
| Apple Clang static analyzer | Passed across all production and tool `.cpp` files |
| BytePong reproduction | Passed in Debug, Release, and sanitizer builds |
| `git diff --check` | Passed |
| Fresh documented Release build | 4/4 CTest entries passed; ROM and ZIP package generated |

`clang-tidy` was not installed, and no global package installation was performed. The Apple
Clang analyzer was used as the available static-analysis equivalent. The committed
`.clang-tidy` policy and CI-ready compile database remain available for environments that
provide clang-tidy.

## BytePong evidence

- Generated/tracked ROM size: 246 bytes
- ROM SHA-256: `6f9cc791e840fda5a694a9479120c29897ea06080e1066638d588105efe68c24`
- Gameplay screenshot: `docs/assets/bytepong-gameplay.png`, 768×384 RGBA PNG
- Screenshot SHA-256: `c69a83138c28538ba872d973f508b2d799fc6ab5510548393e2b5cca8dae5c9d`

The screenshot was captured from the actual SDL renderer after 8,000 instructions of the
generated ROM. It visibly records a 1–0 score, proving gameplay state progressed beyond the
initial frame. The smoke test also observed changing frame hashes, delay-timer use,
sound-timer use, scoring, keypad-driven paddle movement, and reset behavior.

## Install and package verification

The Release tree installed successfully into an isolated prefix. The installed executable
found `share/bytechip8/bytepong.ch8` without using the build-time ROM path, ran through SDL's
dummy drivers, captured a frame, and exited cleanly.

CPack generated `ByteChip8-1.0.0-Darwin.zip` with the executable, ROM, screenshot, license,
notices, README, and documentation. Packages are build artifacts and are intentionally
ignored rather than committed.

## Desktop and manual QA limitation

Visible manual gameplay could not be run from this Codex execution host. A direct Release
launch reached native Cocoa SDL but failed before window creation with “the video driver did
not add any displays”; Launch Services also rejected both the raw executable and a valid,
ad-hoc-signed temporary `.app` wrapper because this subprocess environment has no usable
desktop service. Therefore the following must **not** be interpreted as manually passed:

- visible paddle play with physical keys;
- an audible buzzer through real hardware;
- observing pause/reset/mute status in the native title bar;
- observing a live resize or fullscreen transition;
- closing the visible window interactively.

The best available automated equivalents did pass: SDL initialized with dummy video/audio,
rendered genuine gameplay, mapped `Q` to virtual key 4, recognized Space/F2/F11/M/F12/Escape,
captured renderer output, exercised the game's delay and sound timers, and exited cleanly.
The project is not claiming the unavailable visible checks as passing.

A developer with a normal macOS desktop can complete the remaining observation in under two
minutes by following the seven-step checklist in `docs/TESTING.md`.

## Repository hygiene

Before the final commits, the source tree was scanned for secrets, private keys, build paths,
unfinished-work markers, debug output, crash artifacts, and non-allowlisted binaries. Build,
package, local-tool, and temporary manual-wrapper directories are covered by `.gitignore`.
The only intentional binary source artifacts are the 246-byte original ROM and gameplay PNG.
