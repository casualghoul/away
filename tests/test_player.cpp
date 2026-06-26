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
