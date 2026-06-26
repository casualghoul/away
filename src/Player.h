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
