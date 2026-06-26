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
    sdl_inited_ = true;
    if (!SDL_CreateWindowAndRenderer("Away", kWindowWidth, kWindowHeight, 0,
                                     &window_, &renderer_)) {
        std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n",
                     SDL_GetError());
        return;
    }
    SDL_SetRenderVSync(renderer_, 1);
    if (!loadPlayer()) {
        return;
    }
    ok_ = true;
}

Game::~Game() {
    if (player_.texture) SDL_DestroyTexture(player_.texture);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    if (sdl_inited_) SDL_Quit();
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
        // Clamp huge frame gaps (e.g. after a debugger pause or stall) so the
        // accumulator can't run hundreds of catch-up steps at once ("spiral of death").
        if (frameTime > 0.25f) frameTime = 0.25f;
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
