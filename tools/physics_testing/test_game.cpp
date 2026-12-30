#include <stdio.h>
#include <string.h>
#include "missions/game.h"
static int bad;
#define EXPECT(c, ...) do { if (!(c)) { bad++; printf("  FAIL %s  ", #c); printf(__VA_ARGS__); puts(""); } } while (0)
extern const Mission kIncidents[]; extern const int kIncidentCount;
static void idle(Game& g, int n, u32 held = 0) { Pad p; p.held = held; for (int i = 0; i < n; i++) g.step(p); }
int gameFailures() { return bad; }
void testGame() {
    SaveData s; saveDefaults(s); EXPECT(saveValid(s), "defaults"); SaveData c = s; c.incidents = 5; EXPECT(!saveValid(c), "corruption not detected"); c = s; c.version = 9; EXPECT(!saveValid(c), "version");
    SaveData sl[2] = {s, s}; sl[1].sequence = 4; sl[1].swings = 42; saveSeal(sl[1]); SaveData o; EXPECT(saveChoose(sl, o) == 1 && o.swings == 42, "newest"); ((u8*)&sl[1])[20] ^= 0x40; EXPECT(saveChoose(sl, o) == 0, "fallback slot");
    memset(sl, 0xFF, sizeof sl); EXPECT(saveChoose(sl, o) == -1 && saveValid(o), "blank media");
    // Issue 1, played by a simple scripted hero in both modes.
    for (int lh = 0; lh < 2; lh++) {
        s.littleHero = lh; saveSeal(s); Game g; g.begin(s); EXPECT(g.mission == &kMissions[0], "tutorial first"); int seen = -1, t = 0; Pad p; u32 prev = 0;
        for (; t < 60 * 240 && g.save.storyStep == 0; t++) {
            if (g.stepNo != seen) seen = g.stepNo;
            if (g.nTalk && (t % 50) == 0) g.skipTalk();
            StepType ty = g.mission->steps[g.stepNo].type; u32 k = 0; int ph = t % 90;
            if (ty == S_MOVE) k = (t / 40) & 1 ? PAD_LEFT : PAD_RIGHT; else if (ty == S_JUMP) k = ph < 8 ? PAD_A : 0; else if (ty == S_LOOK) k = PAD_L | PAD_LEFT;
            else if (ty == S_ATTACH) k = PAD_R | PAD_UP; else if (ty == S_RELEASE) k = g.p.state == ST_SWING && g.p.vel.y < F(3) ? PAD_R | PAD_UP : 0; else if (ty == S_CHAIN) k = PAD_UP | (lh || (g.p.state != ST_SWING ? ph % 20 > 3 : g.p.vel.y < F(6)) ? PAD_R : 0);
            else if (ty == S_LAND_AT || ty == S_NUGGET) { g.p.pos = g.target; g.p.pos.y += F(ty == S_NUGGET ? .2 : 1); g.p.vel = {0, 0, 0}; g.p.state = ST_AIR; idle(g, 40); }
            p.down = k & ~prev; p.up = prev & ~k; p.held = prev = k; g.step(p);
        }
        EXPECT(g.save.storyStep == 1, "mode %d stopped at step %d after %d s", lh, g.stepNo, t / 60); printf("  tutorial finished in %d s (%s)\n", t / 60, lh ? "Little Hero" : "Standard");
    }
    // Every other story step and incident can be completed by reaching its target.
    s.littleHero = 0; saveSeal(s);
    auto play = [&](const Mission* m, bool story) {
        Game g; g.begin(s); g.offerAt = kRoofs[2].p; g.startMission(m, story); int t = 0; Pad p; u32 prev = 0; int inc = g.save.incidents, st = g.save.storyStep;
        for (; t < 60 * 120 && g.mission; t++) {
            if (t % 20 == 0) g.skipTalk();
            StepType ty = g.mission->steps[g.stepNo].type; u32 k = 0;
            if (g.hasTarget && t % 30 == 0) { Vec q = g.propVisible && !g.carrying ? g.prop : g.target; if (ty == S_FIGHT) q.x += F(1.4); g.p.pos = q; g.p.pos.y += F(.1); g.p.vel = {0, 0, 0}; g.p.state = ST_AIR; }
            if (ty == S_FIGHT) k = t % 30 == 12 ? PAD_B : t % 30 == 20 ? PAD_Y : 0;
            p.down = k & ~prev; p.up = prev & ~k; p.held = prev = k; g.step(p);
        }
        EXPECT(!g.mission && (story ? g.save.storyStep > st : g.save.incidents > inc), "%s stuck at step %d", m->title, g.stepNo);
    };
    for (int i = 1; i < kMissionCount; i++) play(&kMissions[i], true);
    for (int i = 0; i < kIncidentCount; i++) play(&kIncidents[i], false);
    // Timed missions fail cleanly, except in Little Hero mode.
    { Game g; g.begin(s); g.offerAt = kRoofs[2].p; g.startMission(&kIncidents[1], false); g.save.storyStep = kMissionCount; idle(g, 60 * 70); EXPECT(!g.mission || g.mission != &kIncidents[1], "timer ignored"); }
    // Races.
    for (int r = 0; r < RACE_COUNT; r++) { Game g; g.begin(s); g.mission = nullptr; g.save.storyStep = kMissionCount; const Race& q = kRaces[r]; for (int i = 0; i < q.n; i++) { g.p.pos = q.rings[i]; g.p.pos.y -= F(.8); g.p.vel = {0, 0, 0}; g.p.state = ST_AIR; idle(g, 3); } EXPECT(g.save.raceBest[r] > 0 && g.race < 0, "race %d", r);
        for (int i = 0; i < q.n; i++) { const Box* b[2]; Vec c = q.rings[i]; EXPECT(!gatherBoxes({c.x - F(1.5), c.y - F(1.5), c.z - F(1.5)}, {c.x + F(1.5), c.y + F(1.5), c.z + F(1.5)}, b, 2), "race %d ring %d is inside a building", r, i); } }
    // Every collectible can be touched and is remembered.
    { Game g; g.begin(s); g.mission = nullptr; g.save.storyStep = kMissionCount; for (int i = 0; i < kItemCount; i++) { g.p.pos = kItems[i].p; g.p.pos.y -= F(.8); g.p.vel = {0, 0, 0}; g.p.state = ST_AIR; idle(g, 1); } int n = 0; for (int i = 0; i < kItemCount; i++) n += g.taken(i); EXPECT(n == kItemCount, "%d of %d", n, kItemCount); }
}
