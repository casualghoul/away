#pragma once

// Movement intent for one frame, decoupled from SDL so Player is testable.
struct InputState {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
};
