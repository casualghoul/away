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
