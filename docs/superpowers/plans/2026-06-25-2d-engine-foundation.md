# 2D Engine Foundation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the first vertical slice of a 2D game engine in C++ — a window with a sprite you can move with the keyboard, driven by a fixed-timestep game loop.

**Architecture:** SDL3 handles the window, input, and 2D rendering. A small static library (`away_lib`) holds the game code (`Game`, `Player`) and is linked into both the game executable (`away`) and a test executable (`away_tests`). `Player` is decoupled from SDL input via a plain `InputState` struct so its movement logic is unit-tested without a display. `Game` owns the SDL window/renderer lifecycle and runs the loop.

**Tech Stack:** C++17, GCC, CMake (with FetchContent), SDL3, SDL3_image (PNG loading), doctest (unit tests).

## Global Constraints

- **Language standard:** C++17 (`CMAKE_CXX_STANDARD 17`, required).
- **Compiler:** GCC.
- **Build system:** CMake ≥ 3.20. Build with `cmake -B build && cmake --build build`. Configure once, rebuild with `cmake --build build`.
- **Dependencies:** SDL3, SDL3_image, doctest — all via CMake `FetchContent`. No system packages required.
- **Platform now:** Linux only is built/run. Code must stay portable C++17 + SDL (no OS-specific headers/APIs).
- **Fixed timestep:** simulation updates run at `FIXED_DT = 1.0f / 60.0f` seconds via an accumulator; rendering happens once per frame.
- **Window:** 800×600, titled `Away`.
- **Player speed:** `200.0f` pixels/second.
- **Assets:** loaded relative to the executable's directory via `SDL_GetBasePath()`; CMake copies `assets/` next to the built executable after each build.

**Note on SDL3 version tags:** the plan pins `release-3.2.0` for SDL3 and SDL3_image. If a pinned tag fails to fetch, use the latest `release-3.x` / `release-3.x.y` tag from the respective libsdl-org repo. SDL3 (not SDL2) API names are used throughout (e.g. `SDL_EVENT_QUIT`, `SDL_RenderTexture`, `SDL_GetKeyboardState` returning `const bool *`).

---

## File Structure

```
away/
  CMakeLists.txt          # build: FetchContent deps, away_lib, away exe, away_tests
  assets/
    player.png            # placeholder sprite (already created)
  src/
    main.cpp              # entry point: construct Game, run it
    InputState.h          # plain movement-intent struct (no SDL)
    Player.h / Player.cpp # position, velocity, texture; handleInput/update/draw
    Game.h / Game.cpp     # owns window+renderer, runs the fixed-timestep loop
  tests/
    test_player.cpp       # doctest unit tests for Player logic
  README.md               # build + run instructions
```

Responsibilities:
- **`InputState`** — four booleans describing movement intent. Decouples `Player` from SDL.
- **`Player`** — owns its position/velocity/texture; pure movement math (`handleInput`, `update`) + a `draw`.
- **`Game`** — SDL lifecycle + game loop; translates SDL input into `InputState`.
- **`main`** — constructs `Game`, calls `run()`, returns its code.
- **`away_lib`** — static lib compiling `Player.cpp` + `Game.cpp`, shared by exe and tests.

---

## Task 1: Build system + toolchain scaffold

Proves the toolchain works end to end: CMake configures, FetchContent pulls SDL3 + doctest, the game exe links SDL and runs, and the test exe runs. No game logic yet.

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/main.cpp`
- Create: `tests/test_player.cpp`

**Interfaces:**
- Consumes: nothing.
- Produces: a configured CMake project with targets `away` (executable) and `away_tests` (CTest test); FetchContent-provided targets `SDL3::SDL3` and `doctest::doctest`.

- [ ] **Step 1: Write the failing test**

Create `tests/test_player.cpp`:

```cpp
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

TEST_CASE("toolchain sanity") {
    CHECK(1 + 1 == 2);
}
```

- [ ] **Step 2: Write the minimal CMakeLists**

Create `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.20)
project(away LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- SDL3 ---
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.2.0
)
FetchContent_MakeAvailable(SDL3)

# --- doctest ---
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

# --- game executable ---
add_executable(away src/main.cpp)
target_link_libraries(away PRIVATE SDL3::SDL3)

# --- tests ---
enable_testing()
add_executable(away_tests tests/test_player.cpp)
target_link_libraries(away_tests PRIVATE doctest::doctest)
add_test(NAME away_tests COMMAND away_tests)
```

- [ ] **Step 3: Write the minimal main**

Create `src/main.cpp`:

```cpp
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstdio>

int main(int argc, char *argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    std::printf("SDL initialized OK\n");
    SDL_Quit();
    return 0;
}
```

- [ ] **Step 4: Configure (downloads + builds SDL3 — slow first time)**

Run: `cmake -B build`
Expected: ends with `-- Generating done` and `-- Build files have been written to: .../build`. The first configure clones SDL3 and doctest; this can take a minute or two.

- [ ] **Step 5: Build**

Run: `cmake --build build`
Expected: compiles SDL3 (first time only), then `away` and `away_tests`. Ends with no errors. The first build is slow (SDL3 compiles); later builds are fast.

- [ ] **Step 6: Run the game exe**

Run: `./build/away`
Expected: prints `SDL initialized OK` and exits with status 0. Verify: `echo $?` prints `0`.

- [ ] **Step 7: Run the tests**

Run: `ctest --test-dir build --output-on-failure`
Expected: `100% tests passed, 0 tests failed out of 1`.

- [ ] **Step 8: Commit**

```bash
printf 'build/\n' > .gitignore
git add .gitignore CMakeLists.txt src/main.cpp tests/test_player.cpp
git commit -m "Add build scaffold: CMake + SDL3 + doctest, minimal main and test"
```

---

## Task 2: Player movement logic (TDD)

The pure, testable core: `InputState` and `Player`'s `handleInput`/`update` math. `draw` is implemented here too (it compiles against SDL but is exercised later by `Game`). No window needed for the tests.

**Files:**
- Create: `src/InputState.h`
- Create: `src/Player.h`
- Create: `src/Player.cpp`
- Modify: `tests/test_player.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `SDL3::SDL3` (for `SDL_Texture`, `SDL_Renderer`, `SDL_FRect`).
- Produces:
  - `struct InputState { bool up=false, down=false, left=false, right=false; };`
  - `class Player` with public fields `float x, y, vx, vy, w, h, speed;` and `SDL_Texture* texture;`
  - `void Player::handleInput(const InputState& in)` — sets `vx`/`vy` to `±speed`/`0` from intent (`right` adds `+speed`, `left` adds `−speed`; `down` adds `+speed`, `up` adds `−speed`; opposite keys cancel).
  - `void Player::update(float dt)` — `x += vx*dt; y += vy*dt;`
  - `void Player::draw(SDL_Renderer* renderer)` — blits `texture` at `{x, y, w, h}`.

- [ ] **Step 1: Write the failing tests**

Replace the contents of `tests/test_player.cpp` with:

```cpp
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include "Player.h"
#include "InputState.h"

TEST_CASE("no input means no velocity") {
    Player p;
    p.handleInput(InputState{});
    CHECK(p.vx == doctest::Approx(0.0f));
    CHECK(p.vy == doctest::Approx(0.0f));
}

TEST_CASE("right key moves positive x at speed") {
    Player p;
    p.speed = 200.0f;
    InputState in;
    in.right = true;
    p.handleInput(in);
    CHECK(p.vx == doctest::Approx(200.0f));
    CHECK(p.vy == doctest::Approx(0.0f));
}

TEST_CASE("opposite keys cancel out") {
    Player p;
    p.speed = 200.0f;
    InputState in;
    in.left = true;
    in.right = true;
    p.handleInput(in);
    CHECK(p.vx == doctest::Approx(0.0f));
}

TEST_CASE("up key moves negative y (screen coords)") {
    Player p;
    p.speed = 200.0f;
    InputState in;
    in.up = true;
    p.handleInput(in);
    CHECK(p.vy == doctest::Approx(-200.0f));
}

TEST_CASE("update integrates position from velocity") {
    Player p;
    p.x = 100.0f;
    p.y = 50.0f;
    p.vx = 200.0f;
    p.vy = -100.0f;
    p.update(0.5f);
    CHECK(p.x == doctest::Approx(200.0f));   // 100 + 200*0.5
    CHECK(p.y == doctest::Approx(0.0f));     // 50 + (-100)*0.5
}
```

- [ ] **Step 2: Write the headers**

Create `src/InputState.h`:

```cpp
#pragma once

// Movement intent for one frame, decoupled from SDL so Player is testable.
struct InputState {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
};
```

Create `src/Player.h`:

```cpp
#pragma once

#include <SDL3/SDL.h>
#include "InputState.h"

class Player {
public:
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    float speed = 200.0f;
    SDL_Texture* texture = nullptr;

    void handleInput(const InputState& in);
    void update(float dt);
    void draw(SDL_Renderer* renderer) const;
};
```

- [ ] **Step 3: Write the implementation**

Create `src/Player.cpp`:

```cpp
#include "Player.h"

void Player::handleInput(const InputState& in) {
    vx = 0.0f;
    vy = 0.0f;
    if (in.right) vx += speed;
    if (in.left)  vx -= speed;
    if (in.down)  vy += speed;
    if (in.up)    vy -= speed;
}

void Player::update(float dt) {
    x += vx * dt;
    y += vy * dt;
}

void Player::draw(SDL_Renderer* renderer) const {
    if (!texture) return;
    SDL_FRect dst{x, y, w, h};
    SDL_RenderTexture(renderer, texture, nullptr, &dst);
}
```

- [ ] **Step 4: Wire the static lib into CMake**

Replace `CMakeLists.txt` with:

```cmake
cmake_minimum_required(VERSION 3.20)
project(away LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- SDL3 ---
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.2.0
)
FetchContent_MakeAvailable(SDL3)

# --- doctest ---
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

# --- shared game library ---
add_library(away_lib STATIC
  src/Player.cpp
)
target_include_directories(away_lib PUBLIC src)
target_link_libraries(away_lib PUBLIC SDL3::SDL3)

# --- game executable ---
add_executable(away src/main.cpp)
target_link_libraries(away PRIVATE away_lib)

# --- tests ---
enable_testing()
add_executable(away_tests tests/test_player.cpp)
target_link_libraries(away_tests PRIVATE away_lib doctest::doctest)
add_test(NAME away_tests COMMAND away_tests)
```

- [ ] **Step 5: Run tests to verify they fail, then pass**

Run: `cmake -B build && cmake --build build`
Then: `ctest --test-dir build --output-on-failure`
Expected: `100% tests passed, 0 tests failed out of 1` (doctest reports all 5 cases inside the single `away_tests` test). If you ran before writing `Player.cpp`, the build would fail with undefined references — confirming the tests exercise real code.

- [ ] **Step 6: Commit**

```bash
git add src/InputState.h src/Player.h src/Player.cpp tests/test_player.cpp CMakeLists.txt
git commit -m "Add Player movement logic with unit tests"
```

---

## Task 3: Game window + fixed-timestep loop

The SDL lifecycle and game loop, with no sprite yet — it clears the screen to a solid color so you can see the window and loop working. Verified by running and observing (a window can't be unit-tested without a display).

**Files:**
- Create: `src/Game.h`
- Create: `src/Game.cpp`
- Modify: `src/main.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `SDL3::SDL3`.
- Produces:
  - `class Game` with `Game()`, `~Game()`, `int run()`, and a `bool ok_` readiness flag.
  - `Game()` initializes SDL video and creates an 800×600 window titled `Away` plus a renderer; on failure logs the SDL error and leaves `ok_ == false`.
  - `int run()` returns `0` on clean exit, `1` if construction failed.

- [ ] **Step 1: Write the Game header**

Create `src/Game.h`:

```cpp
#pragma once

#include <SDL3/SDL.h>

class Game {
public:
    Game();
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // Runs the main loop until the window is closed.
    // Returns 0 on clean exit, 1 if setup failed.
    int run();

private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    bool ok_ = false;

    static constexpr int kWindowWidth = 800;
    static constexpr int kWindowHeight = 600;
    static constexpr float kFixedDt = 1.0f / 60.0f;
};
```

- [ ] **Step 2: Write the Game implementation**

Create `src/Game.cpp`:

```cpp
#include "Game.h"
#include <cstdio>

Game::Game() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return;
    }
    if (!SDL_CreateWindowAndRenderer("Away", kWindowWidth, kWindowHeight, 0,
                                     &window_, &renderer_)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n",
                     SDL_GetError());
        return;
    }
    ok_ = true;
}

Game::~Game() {
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
}

int Game::run() {
    if (!ok_) return 1;

    bool running = true;
    Uint64 previous = SDL_GetTicks();
    float accumulator = 0.0f;

    while (running) {
        Uint64 now = SDL_GetTicks();
        float frameTime = static_cast<float>(now - previous) / 1000.0f;
        previous = now;
        accumulator += frameTime;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        while (accumulator >= kFixedDt) {
            // simulation step (no entities yet)
            accumulator -= kFixedDt;
        }

        SDL_SetRenderDrawColor(renderer_, 30, 30, 46, 255);
        SDL_RenderClear(renderer_);
        SDL_RenderPresent(renderer_);
    }
    return 0;
}
```

- [ ] **Step 3: Rewrite main to use Game**

Replace `src/main.cpp` with:

```cpp
#include <SDL3/SDL_main.h>
#include "Game.h"

int main(int argc, char *argv[]) {
    Game game;
    return game.run();
}
```

- [ ] **Step 4: Add Game.cpp to the library**

In `CMakeLists.txt`, change the `away_lib` source list from:

```cmake
add_library(away_lib STATIC
  src/Player.cpp
)
```

to:

```cmake
add_library(away_lib STATIC
  src/Player.cpp
  src/Game.cpp
)
```

- [ ] **Step 5: Build**

Run: `cmake -B build && cmake --build build`
Expected: builds with no errors.

- [ ] **Step 6: Run and observe the window**

Run: `./build/away`
Expected: a 800×600 window titled `Away` opens, filled with a dark blue-grey color. Closing the window (title-bar X) exits the program. Verify clean exit: after closing, `echo $?` prints `0`.

- [ ] **Step 7: Verify tests still pass**

Run: `ctest --test-dir build --output-on-failure`
Expected: `100% tests passed`.

- [ ] **Step 8: Commit**

```bash
git add src/Game.h src/Game.cpp src/main.cpp CMakeLists.txt
git commit -m "Add Game class with window and fixed-timestep loop"
```

---

## Task 4: Load sprite + move it with the keyboard

Wires everything together: load `assets/player.png`, hold a `Player` in `Game`, translate SDL keyboard state into `InputState`, drive the player through the fixed-timestep loop, and draw it. Adds SDL3_image and the asset-copy build step. Verified by running and observing movement.

**Files:**
- Modify: `src/Game.h`
- Modify: `src/Game.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `Player` (`handleInput`, `update`, `draw`, fields `x`, `y`, `w`, `h`, `texture`), `InputState`, `SDL3_image::SDL3_image`.
- Produces: a `Game` that loads its sprite in the constructor and renders/moves it in `run()`. No new public API.

- [ ] **Step 1: Add SDL3_image + asset copy to CMake**

Replace `CMakeLists.txt` with:

```cmake
cmake_minimum_required(VERSION 3.20)
project(away LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- SDL3 ---
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.2.0
)
FetchContent_MakeAvailable(SDL3)

# --- SDL3_image (PNG loading) ---
set(SDLIMAGE_VENDORED ON CACHE BOOL "" FORCE)
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JPG OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TIF OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  SDL3_image
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
  GIT_TAG release-3.2.0
)
FetchContent_MakeAvailable(SDL3_image)

# --- doctest ---
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

# --- shared game library ---
add_library(away_lib STATIC
  src/Player.cpp
  src/Game.cpp
)
target_include_directories(away_lib PUBLIC src)
target_link_libraries(away_lib PUBLIC SDL3::SDL3 SDL3_image::SDL3_image)

# --- game executable ---
add_executable(away src/main.cpp)
target_link_libraries(away PRIVATE away_lib)

# copy assets next to the executable after each build
add_custom_command(TARGET away POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:away>/assets)

# --- tests ---
enable_testing()
add_executable(away_tests tests/test_player.cpp)
target_link_libraries(away_tests PRIVATE away_lib doctest::doctest)
add_test(NAME away_tests COMMAND away_tests)
```

- [ ] **Step 2: Add a Player member to Game.h**

Replace `src/Game.h` with:

```cpp
#pragma once

#include <SDL3/SDL.h>
#include "Player.h"

class Game {
public:
    Game();
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // Runs the main loop until the window is closed.
    // Returns 0 on clean exit, 1 if setup failed.
    int run();

private:
    bool loadPlayer();

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    Player player_;
    bool ok_ = false;

    static constexpr int kWindowWidth = 800;
    static constexpr int kWindowHeight = 600;
    static constexpr float kFixedDt = 1.0f / 60.0f;
};
```

- [ ] **Step 3: Load the sprite and drive the player in Game.cpp**

Replace `src/Game.cpp` with:

```cpp
#include "Game.h"
#include "InputState.h"
#include <SDL3_image/SDL_image.h>
#include <cstdio>
#include <string>

Game::Game() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return;
    }
    if (!SDL_CreateWindowAndRenderer("Away", kWindowWidth, kWindowHeight, 0,
                                     &window_, &renderer_)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n",
                     SDL_GetError());
        return;
    }
    if (!loadPlayer()) {
        return;
    }
    ok_ = true;
}

Game::~Game() {
    if (player_.texture) SDL_DestroyTexture(player_.texture);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
}

bool Game::loadPlayer() {
    const char* base = SDL_GetBasePath();
    std::string path = (base ? std::string(base) : std::string()) +
                       "assets/player.png";

    SDL_Surface* surface = IMG_Load(path.c_str());
    if (!surface) {
        std::fprintf(stderr, "IMG_Load failed for %s: %s\n", path.c_str(),
                     SDL_GetError());
        return false;
    }

    player_.texture = SDL_CreateTextureFromSurface(renderer_, surface);
    SDL_DestroySurface(surface);
    if (!player_.texture) {
        std::fprintf(stderr, "SDL_CreateTextureFromSurface failed: %s\n",
                     SDL_GetError());
        return false;
    }

    // Use nearest-neighbour so the pixel-art sprite stays crisp.
    SDL_SetTextureScaleMode(player_.texture, SDL_SCALEMODE_NEAREST);

    SDL_GetTextureSize(player_.texture, &player_.w, &player_.h);
    player_.x = (kWindowWidth - player_.w) / 2.0f;
    player_.y = (kWindowHeight - player_.h) / 2.0f;
    return true;
}

int Game::run() {
    if (!ok_) return 1;

    bool running = true;
    Uint64 previous = SDL_GetTicks();
    float accumulator = 0.0f;

    while (running) {
        Uint64 now = SDL_GetTicks();
        float frameTime = static_cast<float>(now - previous) / 1000.0f;
        previous = now;
        accumulator += frameTime;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        const bool* keys = SDL_GetKeyboardState(nullptr);
        InputState input;
        input.up    = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
        input.down  = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        input.left  = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
        input.right = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];
        player_.handleInput(input);

        while (accumulator >= kFixedDt) {
            player_.update(kFixedDt);
            accumulator -= kFixedDt;
        }

        SDL_SetRenderDrawColor(renderer_, 30, 30, 46, 255);
        SDL_RenderClear(renderer_);
        player_.draw(renderer_);
        SDL_RenderPresent(renderer_);
    }
    return 0;
}
```

- [ ] **Step 4: Build**

Run: `cmake -B build && cmake --build build`
Expected: SDL3_image compiles (first time only), then the project links with no errors. After the build, `assets/player.png` exists next to the executable: `ls build/assets/player.png` shows the file.

- [ ] **Step 5: Run and observe a movable sprite**

Run: `./build/away`
Expected:
- The window opens with the teal sprite centered.
- Holding `W`/`A`/`S`/`D` or the arrow keys moves the sprite up/left/down/right; diagonals work.
- Movement is smooth and at a steady speed.
- Closing the window exits with status 0 (`echo $?` → `0`).

- [ ] **Step 6: Verify tests still pass**

Run: `ctest --test-dir build --output-on-failure`
Expected: `100% tests passed`.

- [ ] **Step 7: Commit**

```bash
git add src/Game.h src/Game.cpp CMakeLists.txt
git commit -m "Load sprite and move it with keyboard input"
```

---

## Task 5: README with build and run instructions

Document how to build, run, and test the project so the milestone is reproducible.

**Files:**
- Create: `README.md`

**Interfaces:** none.

- [ ] **Step 1: Write the README**

Create `README.md`:

````markdown
# Away

A small 2D game engine in C++, built for learning game dev and lower-level
programming. Milestone one: a window with a sprite you can move with the keyboard.

## Requirements

- A C++17 compiler (GCC)
- CMake ≥ 3.20
- Git (CMake fetches SDL3, SDL3_image, and doctest automatically)

No system libraries to install — dependencies are downloaded and built by CMake
on the first configure (which therefore takes a couple of minutes).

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

## Layout

- `src/` — engine and game code (`Game`, `Player`, `InputState`)
- `tests/` — unit tests for the pure movement logic
- `assets/` — sprites and other resources (copied next to the executable on build)

## Platform

Developed and run on Linux. The code is portable C++17 + SDL3, so Windows and
macOS builds are intended to follow with only a toolchain setup (MSVC/MinGW on
Windows; Xcode command-line tools on macOS), not code changes.
````

- [ ] **Step 2: Commit**

```bash
git add README.md
git commit -m "Add README with build, run, and test instructions"
```

---

## Self-Review

**Spec coverage:**
- Toolchain (GCC, C++17, CMake, FetchContent SDL3) → Task 1. ✓
- Project structure (`main`, `Game`, `Player`, `assets`) → Tasks 1–4. ✓
- `Game` owns window/renderer lifecycle + loop → Task 3. ✓
- `Player` state + `handleInput`/`update`/`draw` → Task 2 (logic) + Task 4 (used). ✓
- Fixed-timestep accumulator loop → Task 3, used in Task 4. ✓
- Data flow (SDL events → keyboard → handleInput → update → clear → draw → present) → Task 4. ✓
- Asset loading relative to executable via `SDL_GetBasePath` + asset copy → Task 4. ✓ (Spec said "SDL3 includes image support"; corrected here — PNG needs SDL3_image, added in Task 4.)
- Error handling (log + abort on init/window/texture failure; RAII cleanup) → Tasks 3–4. ✓
- Success criteria (window, visible sprite, WASD/arrows move it, frame-rate-independent, clean exit) → Task 4 Step 5. ✓
- Cross-platform note → README, Task 5. ✓

**Placeholder scan:** No TBD/TODO; all code and commands are concrete. The SDL3 version-tag fallback note is concrete guidance, not a placeholder.

**Type consistency:** `InputState` fields (`up/down/left/right`), `Player` fields (`x/y/vx/vy/w/h/speed/texture`), and methods (`handleInput`, `update`, `draw`) are used identically across Tasks 2 and 4. `Game` API (`run`, `ok_`, `loadPlayer`) consistent across Tasks 3 and 4. ✓
