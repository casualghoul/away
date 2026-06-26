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
