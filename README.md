# Away

A small 2D game engine in C++, built for learning game dev and lower-level
programming. Milestone one: a window with a sprite you can move with the keyboard.

## Requirements

- A C++17 compiler (GCC)
- CMake ≥ 3.20
- Git (CMake fetches SDL3, SDL3_image, and doctest automatically)

No SDL packages to install — dependencies are downloaded and built by CMake on the
first configure (which therefore takes a few minutes). On Linux you do need the
usual build toolchain and X11/Wayland development headers, e.g. on Debian/Ubuntu:

```bash
sudo apt install build-essential cmake git \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev \
  libxfixes-dev libxkbcommon-dev libwayland-dev wayland-protocols libxcb1-dev
```

## Build

```bash
cmake -B build
cmake --build build
```

## Run

```bash
./build/away
```

A window opens with a sprite in the center. Move it with **WASD** or the **arrow
keys**. Close the window to quit.

## Test

```bash
ctest --test-dir build --output-on-failure
```

The unit tests cover the pure movement logic (`Player::handleInput` / `update`).
The window and rendering are verified by running the game.

## Layout

- `src/` — engine and game code
  - `Game` — owns the SDL window/renderer and runs the fixed-timestep loop
  - `Player` — position, velocity, texture; input/update/draw
  - `InputState` — movement intent, decoupled from SDL so `Player` is testable
- `tests/` — doctest unit tests for the movement logic
- `assets/` — sprites and other resources (copied next to the executable on build)
- `docs/superpowers/` — design spec and implementation plan

## Platform

Developed and run on Linux. The code is portable C++17 + SDL3, so Windows and
macOS builds are intended to follow with only a toolchain setup (MSVC/MinGW on
Windows; Xcode command-line tools on macOS), not code changes.
