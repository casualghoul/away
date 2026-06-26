# 2D Engine Foundation — "Movable Sprite" Milestone

**Date:** 2026-06-25
**Status:** Approved (design)

## Goal

Lay the basic pieces of a 2D game engine in C++, used to explore game ideas — with a
loose long-term direction of a bullet-hell platformer. This spec covers **milestone one
only**: a clean vertical slice that opens a window, runs a real game loop, and lets you
move a sprite with the keyboard. It exists to teach game-dev fundamentals and to give
later features (physics, collision, bullets) a solid foundation to grow from.

The project is built and run on **Linux first**, but is **cross-platform by design**
(Linux, Windows, macOS) so that producing builds on the other platforms later is a
configuration step, not a rewrite.

## Non-Goals (YAGNI)

Explicitly out of scope for this milestone:

- Gravity, jumping, or any physics
- Collision detection
- Audio
- An entity/component system
- Bullets, enemies, or any game-specific mechanics
- Render interpolation / sub-frame smoothing
- Hand-written OpenGL/Vulkan rendering (we use SDL3's 2D renderer; GPU-pipeline learning
  is deliberately deferred to a separate project)
- Building/verifying on Windows or macOS (code will be portable, but only Linux is
  exercised now)

## Toolchain & Build

- **Language:** C++17
- **Compiler:** GCC (already installed)
- **Build system:** CMake. De facto standard for cross-platform C++; carries us to
  Windows/macOS later without rework.
  - Build commands: `cmake -B build` then `cmake --build build`
  - Run: `./build/away` (exact path TBD by CMake output dir; documented in README/plan)
- **SDL3 acquisition:** CMake `FetchContent` downloads and builds SDL3 as part of the
  build.
  - Rationale: SDL3 (released 2025) is likely not yet in the distro's package repos, and
    FetchContent builds identically across all three target OSes.
  - Cost: first build compiles SDL3 once (~1–2 min), cached thereafter.

## Why This Stack Is Cross-Platform

- **SDL3** runs natively on Linux, Windows, macOS; abstracts OS-specific window, input,
  and event handling.
- **SDL3 2D renderer** auto-selects the GPU backend per platform (OpenGL/Vulkan on Linux,
  Direct3D on Windows, Metal on macOS) — no platform graphics code.
- **CMake + FetchContent** builds the same way on every OS.
- We write only portable C++17 and SDL calls — no `windows.h`, no X11, nothing
  OS-specific.

Caveat: portable ≠ verified. Only Linux is built/run now. Windows/macOS later require a
toolchain on each (MSVC/MinGW; Xcode CLT) and a test pass.

## Project Structure

```
away/
  CMakeLists.txt
  assets/
    player.png            # placeholder sprite
  src/
    main.cpp              # entry point: construct Game, run it
    Game.h / Game.cpp     # owns window + renderer, runs the game loop
    Player.h / Player.cpp # position, velocity, texture; input/update/draw
  docs/superpowers/specs/ # this spec
```

## Components & Boundaries

### `main` (src/main.cpp)
Constructs a `Game` and calls `run()`. Returns its exit status. Nothing else.

### `Game` (src/Game.h, src/Game.cpp)
Owns the application/runtime lifecycle.

- **Responsibilities:**
  - Initialize SDL, create the window and renderer on startup; destroy them and quit SDL
    on shutdown (RAII / clear ownership).
  - Run the main loop (see below).
  - Each tick: poll SDL events, feed input to the player, advance the simulation, render.
- **Dependencies:** SDL3, `Player`.
- **Interface:** `Game()` (sets up), `~Game()` (tears down), `int run()` (blocks until
  quit, returns exit code).
- **Knows nothing** about what a `Player` is internally beyond its `handleInput` /
  `update` / `draw` interface.

### `Player` (src/Player.h, src/Player.cpp)
A self-contained movable entity.

- **State:** position (x, y), velocity (x, y), pointer/handle to its `SDL_Texture`, size.
- **Interface:**
  - `handleInput(keyboardState)` — set velocity from currently-pressed keys.
  - `update(dt)` — integrate position from velocity over `dt`.
  - `draw(renderer)` — blit the texture at its current position.
- **Dependencies:** SDL3 (texture + renderer types).
- Understandable and (in principle) testable without `Game`.

## The Game Loop

Fixed-timestep loop with an accumulator:

1. Compute real elapsed time since last frame (`frameTime`), add to an accumulator.
2. Poll SDL events (quit, window close).
3. Read keyboard state; call `player.handleInput(...)`.
4. While `accumulator >= FIXED_DT` (e.g. 1/60 s): `player.update(FIXED_DT)`; subtract
   `FIXED_DT`. This makes movement frame-rate independent.
5. Render once: clear renderer → `player.draw(renderer)` → present.

Rationale: the fixed-timestep accumulator is the foundational game-loop pattern and worth
learning early. Render interpolation is intentionally omitted for now (YAGNI).

## Data Flow (per frame)

SDL events → keyboard state → `Player::handleInput` sets velocity →
`Player::update(dt)` integrates position → `Game` clears renderer →
`Player::draw` → `SDL_RenderPresent`.

## Asset Loading

Load `assets/player.png` via SDL3 (SDL3 includes image support for common formats).
Resolve the path relative to the executable / a known base path (using SDL's base-path
facility) rather than the current working directory, to avoid the most common
cross-platform asset-loading bug. Exact mechanism finalized in the implementation plan.

## Error Handling

- SDL init / window / renderer / texture-load failures: log the SDL error and abort
  startup with a non-zero exit code (no point continuing without a window or sprite).
- Resource cleanup happens deterministically in destructors / RAII so a failure path does
  not leak the window or renderer.

## Success Criteria

Running the built executable on Linux:

1. A window opens.
2. The player sprite (from `assets/player.png`) is visible.
3. WASD and/or arrow keys move the sprite smoothly around the window.
4. Movement speed is consistent regardless of frame rate (fixed-timestep working).
5. Closing the window exits cleanly with status 0 and no leaked resources.

## Future Milestones (context, not in scope)

- M2: a floor + gravity + jumping (platformer feel)
- M3: collision detection
- M4: bullets / projectiles
- Later: enemies, levels, audio, Windows/macOS build verification
