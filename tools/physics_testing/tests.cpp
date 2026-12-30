// Host-side tests. They compile the exact fixed-point code that ships in the ROM.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "camera/camera.h"
#include "missions/items.h"
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("  FAIL %s:%d %s  ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); puts(""); } } while (0)
static double D(fx v) { return v / 4096.0; }
static bool insideAny(Vec p, fx shrink) {
    const Box* b[4];
    return gatherBoxes({p.x - HALF_W + shrink, p.y + shrink, p.z - HALF_W + shrink}, {p.x + HALF_W - shrink, p.y + BODY_H - shrink, p.z + HALF_W - shrink}, b, 4) > 0;
}
static double energyOf(const Player& p) { double v = D(p.speed()); return .5 * v * v + D(T.gravity) * D(p.pos.y); }
// A street with room: hangs the player from a hand-made pivot far above the harbour.
static Player hang(double len, double angDeg) {
    Player p; p.reset({F(570), F(60), F(570)}, 0);
    p.state = ST_SWING; p.anchor = 0; p.nPivots = 1; p.pivot[0] = {F(570), F(100), F(570)}; p.rope = p.ropeWanted = F(len);
    p.pos = {F(570), F(100 - len * cos(angDeg * M_PI / 180)) - HAND_H, F(570 - len * sin(angDeg * M_PI / 180))};
    p.stateFrames = 10; return p;
}
static void testMaths() {
    for (int a = 0; a < 32768; a += 37) { CHECK(fabs(D(fsin(a)) - sin(a * M_PI / 16384)) < .0012, "a=%d", a); s32 e = wrapAngle(fatan2(fsin(a), fcos(a)) - a); CHECK(iabs(e) < DEG(0.4), "a=%d e=%d", a, e); }
    CHECK(length({F(3), F(4), F(12)}) == F(13), "%f", D(length({F(3), F(4), F(12)})));
}
static void testRope() {
    tuningStandard(); T.pump = 0; T.lateralAssist = 0; T.softDrag = 0;
    Player p = hang(20, 60); Pad r; r.held = PAD_R; double e0 = energyOf(p), emin = 1e9, emax = -1e9, worst = 0; int cross = 0; fx lz = p.pos.z;
    for (int i = 0; i < 60 * 30; i++) {
        p.step(r, 0); if (p.state != ST_SWING) { CHECK(false, "fell off at step %d", i); break; }
        double d = D(length(p.hand() - p.pivot[0])); worst = fmax(worst, d - 20); double e = energyOf(p); emin = fmin(emin, e); emax = fmax(emax, e);
        if ((lz < F(570)) != (p.pos.z < F(570))) cross++;
        lz = p.pos.z;
    }
    CHECK(worst < .02, "rope overshoot %.4f m", worst);
    CHECK(emax < e0 + 14, "energy grew %.1f -> %.1f", e0, emax); CHECK(emin > e0 - 90, "energy lost %.1f -> %.1f", e0, emin);
    CHECK(cross >= 10, "only %d passes through the bottom in 30 s", cross);
    printf("  pendulum 30 s: energy %.0f .. %.0f (start %.0f J/kg), overshoot %.4f m, %d passes\n", emin, emax, e0, worst, cross);
}
static void testSlack() {
    tuningStandard(); Player p = hang(20, 0); p.pos.y += F(8); p.vel = {0, 0, 0}; Pad r; r.held = PAD_R;
    T.pump = 0; p.step(r, 0); CHECK(p.tension == 0, "slack rope pulls"); CHECK(fabs(D(p.vel.y) + 25.0 / 60) < .02, "slack is not free fall: %f", D(p.vel.y));
    bool taut = false; for (int i = 0; i < 120; i++) { p.step(r, 0); taut |= p.tension > 0; CHECK(D(length(p.hand() - p.pivot[0])) < 20.02, "stretched"); }
    CHECK(taut, "never became taut");
}
static void testRelease() {
    tuningStandard(); Player p = hang(20, 70); Pad r, none; r.held = PAD_R;
    while (!(p.pos.z > F(575))) p.step(r, 0);
    Vec v = p.vel; none.up = PAD_R; p.step(none, 0);
    CHECK(p.state == ST_AIR, "still attached");
    CHECK(p.vel.y >= v.y - F(.5) && p.vel.y <= v.y + T.releaseUp + F(.6), "vy %.2f -> %.2f", D(v.y), D(p.vel.y));
    CHECK(lengthXZ(p.vel) >= lengthXZ(v) - F(.6) && lengthXZ(p.vel) <= lengthXZ(v) + T.releaseFwd + F(.6), "vh %.2f -> %.2f", D(lengthXZ(v)), D(lengthXZ(p.vel)));
}
static void testAnchors() {
    tuningStandard(); Rng r; int found = 0, tried = 0, blocked = 0, low = 0, behind = 0;
    for (int i = 0; i < 4000; i++) {
        Vec from = {F(100) + r.range(F(280)), F(4) + r.range(F(30)), F(40) + r.range(F(300))}; if (insideAny(from, 0)) continue;
        Vec w = yawDir(r.range(TURN)); AnchorQuery q = {from, w * F(18), w, w, -1, -1, true, false}; int a = selectAnchor(q); tried++;
        if (a < 0) continue;
        found++; Vec p = anchorPos(gWorld.anchors[a]), d = p - from;
        blocked += raycast(from, p, nullptr); low += d.y < T.minAnchorRise; behind += dot(d, w) <= 0; CHECK(length(d) <= T.maxAnchorDist + 8, "too far");
        AnchorQuery q2 = q; q2.current = a; q2.vel = q.vel + Vec{F(.3), 0, F(.2)}; (void)q2;
    }
    CHECK(!blocked && !low && !behind, "blocked %d low %d behind %d", blocked, low, behind); CHECK(found > tried * 8 / 10, "found %d of %d", found, tried);
    printf("  anchors: a valid one from %d of %d random downtown positions\n", found, tried);
    AnchorQuery sky = {{F(300), F(130), F(300)}, {0,0,0}, yawDir(0), yawDir(0), -1, -1, true, false}; CHECK(selectAnchor(sky) < 0, "anchored to empty sky");
    for (int i = 0; i < gWorld.nAnchors; i++) { Vec p = anchorPos(gWorld.anchors[i]); const Box& b = gWorld.boxes[gWorld.anchors[i].box]; fx dx = tmax(tmax(b.x0 - p.x, p.x - b.x1), 0), dy = tmax(tmax(b.y0 - p.y, p.y - b.y1), 0), dz = tmax(tmax(b.z0 - p.z, p.z - b.z1), 0); CHECK(length({dx, dy, dz}) < F(2.6), "anchor %d floats %.1f m from its building", i, D(length({dx, dy, dz}))); }
}
static void testCollision() {
    tuningStandard(); Rng r; r.s = 99; int bad = 0;
    for (int i = 0; i < 3000; i++) {                     // fire the player at the city at top speed from everywhere
        Player p; p.reset({r.range(CITY), F(2) + r.range(F(60)), r.range(CITY)}, 0); if (insideAny(p.pos, 0)) continue;
        Vec d = normalized({r.range(8192) - 4096, r.range(4096) - 2600, r.range(8192) - 4096}); p.vel = d * F(52); Pad n;
        for (int k = 0; k < 90; k++) { p.step(n, 0); if (insideAny(p.pos, 64)) { bad++; break; } if (p.pos.y < F(-.01) && overLand(p.pos.x, p.pos.z) && !(p.events & EV_SPLASH) && p.pos.y > SEA_LEVEL + F(1)) { bad += p.grounded; } }
    }
    CHECK(!bad, "%d shots ended inside geometry", bad);
}
static void testGround() {
    tuningStandard(); Player p; Vec h = kLandmarks[LM_HOUSE]; p.reset({h.x, h.y + F(3), h.z}, 0); Pad n;
    for (int i = 0; i < 120; i++) p.step(n, 0);
    CHECK(p.state == ST_GROUND && iabs(p.pos.y - h.y) < 32, "roof landing at %.3f, wanted %.3f, %s", D(p.pos.y), D(h.y), kStateNames[p.state]);
    fx y = p.pos.y; for (int i = 0; i < 120; i++) { p.step(n, 0); CHECK(p.pos.y == y, "jitter"); }
    Pad a; a.held = a.down = PAD_A; p.step(a, 0); a.down = 0; for (int i = 0; i < 60; i++) p.step(a, 0);
    Pad u; u.up = PAD_A; p.step(u, 0); CHECK(p.vel.y > F(22), "Moon Jump %.1f", D(p.vel.y));
}
static void testCamera() {
    tuningStandard(); Rng r; r.s = 1234; Player p; Vec h = kLandmarks[LM_HOUSE]; p.reset(h, 0); Camera c; c.sensitivity = 3; c.reset(p); int inside = 0, n = 0; Pad pad;
    for (int i = 0; i < 60 * 240; i++) {
        if (i % 20 == 0) { u32 o = pad.held; pad.held = r.next() & (PAD_UP | PAD_LEFT | PAD_RIGHT | PAD_R | PAD_A) ; pad.held |= PAD_UP; pad.down = pad.held & ~o; pad.up = o & ~pad.held; } else pad.down = pad.up = 0;
        p.step(pad, c.yaw); c.step(p, pad); n++;
        const Box* b[2]; if (gatherBoxes({c.pos.x - 8, c.pos.y - 8, c.pos.z - 8}, {c.pos.x + 8, c.pos.y + 8, c.pos.z + 8}, b, 2)) inside++;
    }
    CHECK(inside == 0, "camera inside a building for %d of %d frames", inside, n);
}
static void testRespawn() {
    tuningStandard(); Player p; Vec h = kLandmarks[LM_HOUSE]; p.reset(h, 0); Pad n; for (int i = 0; i < 60; i++) p.step(n, 0);
    Vec s = p.safePos; p.pos = {F(560), F(5), F(560)}; p.vel = {0, 0, 0}; bool splash = false;
    for (int i = 0; i < 120; i++) { p.step(n, 0); splash |= !!(p.events & EV_SPLASH); }
    CHECK(splash, "no splash"); CHECK(iabs(p.pos.x - s.x) < F(1) && iabs(p.pos.z - s.z) < F(1) && p.state == ST_GROUND, "came back at %.1f %.1f %.1f", D(p.pos.x), D(p.pos.y), D(p.pos.z));
}
void testGame(); int gameFailures();
int main() {
    worldInit();
    struct { const char* n; void (*f)(); } t[] = {{"maths", testMaths}, {"rope constraint", testRope}, {"slack rope", testSlack}, {"release momentum", testRelease}, {"anchor selection", testAnchors}, {"high-speed collision", testCollision}, {"ground and jumping", testGround}, {"camera obstruction", testCamera}, {"respawn", testRespawn}, {"missions and saves", testGame}};
    for (auto& x : t) { int f = fails; printf("%s\n", x.n); x.f(); if (x.f == testGame) fails += gameFailures(); printf("  %s\n", fails == f ? "ok" : "FAILED"); }
    printf("%d checks, %d failures\n", checks, fails); return fails != 0;
}
#ifndef HAVE_GAME
void testGame() {}
int gameFailures() { return 0; }
#endif
