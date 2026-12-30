#pragma once
#include "traversal/player.h"
struct Camera {
    Vec target, pos;
    s32 yaw, pitch;             // pitch is positive when looking down
    fx dist, shown;             // wanted and collision-limited distance
    int manual;                 // frames left before automatic centring resumes
    int sensitivity;            // 1..5
    bool centring;
    int lHold;
    void reset(const Player& p);
    void step(const Player& p, const Pad& pad);
};
