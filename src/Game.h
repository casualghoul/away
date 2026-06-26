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
    bool sdl_inited_ = false;

    static constexpr int kWindowWidth = 800;
    static constexpr int kWindowHeight = 600;
    static constexpr float kFixedDt = 1.0f / 60.0f;
};
