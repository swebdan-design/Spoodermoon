// Traversal state machine, stepped at a fixed 60 Hz.
#pragma once
#include "core/fx.h"
#include "world/world.h"
#include "traversal/tuning.h"

// Same bit layout as the DS key registers.
enum { PAD_A = 1, PAD_B = 2, PAD_SELECT = 4, PAD_START = 8, PAD_RIGHT = 16, PAD_LEFT = 32,
       PAD_UP = 64, PAD_DOWN = 128, PAD_R = 256, PAD_L = 512, PAD_X = 1024, PAD_Y = 2048 };
struct Pad { u32 held = 0, down = 0, up = 0; };

enum State : u8 { ST_GROUND, ST_AIR, ST_SWING, ST_WALLRUN, ST_CRAWL, ST_ZIP, ST_COUNT };
extern const char* const kStateNames[ST_COUNT];

enum Event : u32 {
    EV_JUMP = 1, EV_MOONJUMP = 2, EV_ATTACH = 4, EV_RELEASE = 8, EV_LAND = 16, EV_HEAVY = 32,
    EV_TRICK = 64, EV_ZIP = 128, EV_WALLRUN = 256, EV_SPLASH = 512, EV_BUMP = 1024, EV_NOANCHOR = 2048,
    EV_VAULT = 4096, EV_CRAWL = 8192, EV_FLOAT = 16384, EV_WRAP = 32768, EV_LOOK = 65536, EV_NOENERGY = 131072,
};

constexpr int MAX_PIVOTS = 4;
constexpr fx HALF_W = F(0.45), BODY_H = F(1.5), HAND_H = F(1.35);

struct Player {
    Vec pos, vel, lastVel;        // lastVel: velocity just before the latest collision response
    s32 yaw;                    // facing
    State state;
    bool grounded, diving, floating, charging, sliding;
    // Silk
    int anchor, prevAnchor;     // indices into gWorld.anchors, -1 for none
    Vec pivot[MAX_PIVOTS]; int nPivots;   // pivot[0] is the anchor, the last one is what we hang from
    fx rope;                    // free length from the last pivot
    fx ropeWanted;              // the length the automatic reel aims for
    fx tension;                 // acceleration the silk supplied in the last step
    Vec wallN;                  // outward normal while wall running or crawling
    Vec zipTo;
    // Bookkeeping
    int stateFrames, airFrames, swingBuffer, coyote, chargeFrames, stagger, reattach, aHold;
    int trick, trickFrames, trickMult;
    int chain;                  // consecutive swings without touching the ground
    fx energy;                  // lunar energy, 0..100
    int candidate;              // previewed anchor
    Vec safePos; s32 safeYaw; int safeFrames;
    u32 events;                 // Event bits raised by the last step
    fx landSpeed;
    // Statistics
    fx topSpeed; fx swingDist; int bestChain; u32 swings;
    u32 tick;

    void reset(Vec p, s32 y);
    void step(const Pad& pad, s32 camYaw);
    void respawn();
    fx speed() const { return length(vel); }
    Vec hand() const { return {pos.x, pos.y + HAND_H, pos.z}; }
    bool roping() const { return state == ST_SWING; }

private:
    void setState(State s);
    bool move(Vec d);                                   // axis-separated, true if a wall was hit
    void steer(Vec wish, fx turnDeg, fx accel);
    void limitSpeed();
    void stepGround(const Pad&, Vec wish);
    void stepAir(const Pad&, Vec wish, Vec camF);
    void stepSwing(const Pad&, Vec wish);
    void stepWallRun(const Pad&, Vec wish);
    void stepCrawl(const Pad&, Vec wish, Vec camF);
    void stepZip(const Pad&);
    bool tryAttach(Vec wish, Vec camF);
    void release(bool jump);
    void updateWrap();
    void land();
    bool nearWall(Vec dir, Vec* n);
    void unembed();
    Vec hitN; fx hitTop; bool hitWall;
};

struct AnchorQuery { Vec from, vel, wish, camF; int recent, current; bool steering; bool zip; };
// Best anchor for the situation, or -1. The scoring is described in docs/PHYSICS.md.
int selectAnchor(const AnchorQuery& q);
