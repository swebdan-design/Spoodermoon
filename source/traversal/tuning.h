// Every number that decides how traversal feels. Units: metres, seconds, degrees.
// Little Hero mode copies STANDARD and then changes the assist values (see tuning.cpp).
#pragma once
#include "core/fx.h"

struct Tuning {
    fx gravity        = F(25);     // downward acceleration
    fx runSpeed       = F(11);
    fx runAccel       = F(60);
    fx jumpVel        = F(11.5);   // ordinary jump
    fx moonJumpVel    = F(24);     // fully charged Moon Jump
    fx airAccel       = F(9);      // air control while slow
    fx airTurn        = F(95);     // degrees per second the velocity can be turned in the air
    fx swingTurn      = F(80);     // the same while swinging
    fx swingGravity   = F(1.0);    // gravity multiplier while on the silk
    fx pump           = F(13);     // forward pumping acceleration
    fx pumpMaxSpeed   = F(31);     // pumping fades out completely at this speed
    fx redirect       = F(0.55);   // share of the speed lost at attachment that becomes forward speed
    fx lateralAssist  = F(0.75);   // how much sideways pull from off-centre anchors is cancelled
    fx reelSpeed      = F(9);      // rope shortening speed
    fx minRope        = F(6);
    fx maxAnchorDist  = F(44);
    fx minAnchorRise  = F(6);      // anchors must be at least this far above the player
    fx clearance      = F(3.5);    // the rope reels in so the arc bottoms out this far above the floor
    fx groundLaunch   = F(14);     // hop given when firing silk from the ground
    fx lowPull        = F(48);     // haul towards the anchor when about to scrape the floor
    fx releaseUp      = F(4.5);    // assists applied on release while rising
    fx releaseFwd     = F(1.2);
    fx releaseJump    = F(6.0);    // extra lift for releasing with A
    fx diveGravity    = F(2.0);    // gravity multiplier in a Gravity Dive
    fx softSpeed      = F(33);     // drag starts here...
    fx maxSpeed       = F(52);     // ...and nothing goes faster than this
    fx softDrag       = F(0.9);    // per second, applied to the excess over softSpeed
    fx floatGravity   = F(0.28);
    fx zipSpeed       = F(33);
    fx crawlSpeed     = F(7);
    fx wallRunMin     = F(6);      // speed into the wall needed to start a wall run
    fx camDist        = F(6.6);
    fx camDistFast    = F(9.5);
    fx camHeight      = F(2.1);
    fx camLookAhead   = F(0.16);   // seconds of velocity
    fx camYawRate     = F(3.2);    // proportional turn rate behind the player
    int bufferFrames  = 14;        // early swing presses are remembered for this many 60ths
    int coyoteFrames  = 7;
    bool littleHero   = false;     // auto release and reattach, auto wall run, gentle recovery
    bool autoForward  = false;     // Little Hero option: always steer forwards
};
extern Tuning T;
void tuningStandard();
void tuningLittleHero();
