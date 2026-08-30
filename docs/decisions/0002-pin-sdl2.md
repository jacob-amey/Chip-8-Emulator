# ADR 0002: Pin classic SDL2 2.32.10

- Status: Accepted
- Date: 2026-08-30

## Context

The portfolio needs a stable cross-platform C API for windowing, input, timing, and audio.
SDL3 is a larger API transition, while many development systems still package SDL2.

## Decision

Require exact SDL2 2.32.10 when using a system package. Otherwise fetch the official release
archive with a pinned URL and SHA-256 digest into the build directory. Never apply project
warnings-as-errors to upstream SDL sources.

## Consequences

Local macOS verification uses the installed version without a rebuild. Other environments
can reproduce the same source dependency, at the cost of a longer first build and network
access when the exact package is absent.
