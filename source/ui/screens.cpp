#include <malloc.h>
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "audio/audio.h"
#include "pod_bin.h"
#include "rendering/renderer.h"
#include "sprites_bin.h"
#include "title_bottom_bin.h"
#include "ui/ui.h"

alignas(32) static u8 topPx[256 * 192 / 2]; alignas(32) static u8 podPx[256 * 192];
Canvas gTop = {topPx, true, 192, 0}, gPod = {podPx, false, 192, 0};
static int bgHud = -1, bgPodArt, bgPodText, bgArt; static u8* podArt; static bool gameplay;
static const u8* portrait(int i) { return podArt + 480 + 2 * 49152 + i * 2304; }

static void subLayers() {
    bgPodArt = bgInitSub(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0); bgPodText = bgInitSub(2, BgType_Bmp8, BgSize_B8_256x256, 4, 0);
    bgSetPriority(bgPodArt, 3); bgSetPriority(bgPodText, 1); dmaCopy(kUiPalette, BG_PALETTE_SUB, 32);
    oamInit(&oamSub, SpriteMapping_1D_32, false); dmaCopy(kUiPalette, SPRITE_PALETTE_SUB, 32); dmaCopy(sprites_bin, SPRITE_GFX_SUB, sprites_bin_size);
    gPod.clear(); uiFlush(); bgUpdate();
}
void uiGameplay() {
    gameplay = true; bgHud = bgInit(1, BgType_Text4bpp, BgSize_T_256x256, 0, 1); bgSetPriority(bgHud, 0);
    u16* map = bgGetMapPtr(bgHud); for (int i = 0; i < 1024; i++) map[i] = i < 768 ? i : 767;
    for (int i = 1; i < 16; i++) BG_PALETTE[i] = kUiPalette[i];
    gTop.clear(); subLayers();
    oamInit(&oamMain, SpriteMapping_1D_32, false); dmaCopy(kUiPalette, SPRITE_PALETTE, 32); dmaCopy(sprites_bin, SPRITE_GFX, sprites_bin_size);
    if (!podArt) { podArt = (u8*)malloc(480 + 2 * 49152 + 14 * 2304); decompress(pod_bin, podArt, LZ77); DC_FlushRange(podArt, 480 + 2 * 49152 + 14 * 2304); }
    podInvalidate();
}
void uiStills() {
    gameplay = false; bgHud = -1; free(podArt); podArt = nullptr;                    // the comics need the memory more
    bgArt = bgInit(3, BgType_Bmp8, BgSize_B8_512x256, 8, 0); subLayers(); bgUpdate();
}
extern int gArtBg; int gArtBg;
void uiFlush() {
    if (gPod.y1 > gPod.y0) { int a = gPod.y0 * 256, n = (gPod.y1 - gPod.y0) * 256; DC_FlushRange(podPx + a, n); dmaCopy(podPx + a, (u8*)bgGetGfxPtr(bgPodText) + a, n); gPod.y0 = 192; gPod.y1 = 0; }
    if (bgHud >= 0 && gTop.y1 > gTop.y0) { int a = (gTop.y0 >> 3) * 1024, n = ((gTop.y1 + 7) >> 3) * 1024 - a; DC_FlushRange(topPx + a, n); dmaCopy(topPx + a, (u8*)bgGetGfxPtr(bgHud) + a, n); gTop.y0 = 192; gTop.y1 = 0; }
}
void showImage(const void* lz, bool top, bool bottom, bool tall) {
    u32 size = *(const u32*)lz >> 8; u8* b = (u8*)malloc(size); decompress(lz, b, LZ77); DC_FlushRange(b, size); int px = size - 480, w = !tall && px == 320 * 208 ? 320 : 256;
    if (top) {
        dmaCopy(b, BG_PALETTE + 16, 480); u8* v = (u8*)bgGetGfxPtr(bgArt); int h = tall ? 192 : px / w;
        for (int y = 0; y < h; y++) dmaCopy(b + 480 + y * w, v + y * 512, w);
        bgSetScroll(bgArt, 0, 0); gArtBg = bgArt;
    }
    if (bottom) { dmaCopy(b, BG_PALETTE_SUB + 16, 480); dmaCopy(b + 480 + (tall ? 49152 : 0), bgGetGfxPtr(bgPodArt), 49152); }
    free(b); bgUpdate();
}
void fade(int from, int to, int frames) {        // -16 black .. 0 normal .. 16 white
    for (int i = 0; i <= frames; i++) { setBrightness(3, from + (to - from) * i / frames); swiWaitForVBlank(); audioTick(); }
}

// ---------------------------------------------------------------- top screen

static void sprite(OamState* o, int id, int x, int y, int gfx, int aff, bool hide = false) {
    u16* base = o == &oamMain ? SPRITE_GFX : SPRITE_GFX_SUB; oamSet(o, id, x, y, 0, 0, SpriteSize_16x16, SpriteColorFormat_16Color, (u8*)base + gfx * 128, aff, false, hide, false, false, false);
}
static void hudMarker(int id, Vec at, int gfx) {
    int x, y; bool f = projectPoint(at, &x, &y);
    if (f && x > 12 && x < 244 && y > 34 && y < 180) { sprite(&oamMain, id, x - 8, y - 8, gfx + 2, -1); return; }
    int dx = x - 128, dy = f ? y - 96 : 40; s32 a = fatan2(dx * 64, -dy * 64);                // off screen: an arrow at the edge
    int k = tmax(iabs(dx) * 100 / 112, iabs(dy) * 100 / 66); if (k < 1) k = 1; int ex = 128 + dx * 100 / k, ey = 108 + dy * 100 / k;
    oamRotateScale(&oamMain, id, -a, 256, 256); sprite(&oamMain, id, clampv(ex, 14, 242) - 8, clampv(ey, 40, 178) - 8, gfx, id);
}
void hudUpdate(const Game& g, bool debug, int fps, int cpu) {
    static const char* lastGoal; static int lastDist, lastEnergy = -1, lastTime, lastPop; static bool lastDebug; static u32 n; n++;
    const char* goal = g.objective(); int dist = -1; Vec at = {0, 0, 0}; bool has = false;
    if ((g.mission || g.race >= 0) && g.hasTarget) { at = g.target; at.y += F(2); has = true; } else if (g.offer && !g.mission) { at = g.offerAt; at.y += F(3); has = true; }
    if (g.mission && g.propVisible && !g.carrying) at = g.prop;
    if (has) dist = length(at - g.p.pos) >> 12;
    int cnt = g.stepCount * 100 + (g.race >= 0 ? g.ring * 3 + g.race : 0) + (g.mission ? g.stepNo * 1000 : 0);
    static int lastCnt;
    if (goal != lastGoal || (dist / 5 != lastDist / 5) || cnt != lastCnt) {
        lastGoal = goal; lastDist = dist; lastCnt = cnt; gTop.fill(0, 0, 256, 20, 0); char b[64];
        if (g.race >= 0) sprintf(b, "%s  %d/%d", goal, g.ring, kRaces[g.race].n - 1);
        else if (g.mission && g.mission->steps[g.stepNo].n > 1 && g.stepCount >= 0 && (g.mission->steps[g.stepNo].type == S_CHAIN || g.mission->steps[g.stepNo].type == S_FIGHT || g.mission->steps[g.stepNo].type == S_PIGEONS)) sprintf(b, "%s %d/%d", goal, g.stepCount, g.mission->steps[g.stepNo].n);
        else sprintf(b, "%s", goal);
        gTop.text(kMid, 4, 2, b, UC_YELLOW); if (dist >= 0) { sprintf(b, "%dm", dist); gTop.text(kMid, 252 - textWidth(kMid, b), 2, b, UC_WHITE); }
    }
    int e = g.p.energy >> 12; if (iabs(e - lastEnergy) > 1 || (n & 63) == 0) { lastEnergy = e; gTop.fill(4, 183, 64, 7, UC_INK); gTop.fill(6, 185, e * 60 / 100, 3, UC_CYAN); }
    int secs = g.race >= 0 ? g.raceTime / 6 : g.timeLeft ? g.timeLeft / 6 : -1;
    if (secs != lastTime) { lastTime = secs; gTop.fill(192, 22, 64, 18, 0); if (secs >= 0) { char b[16]; sprintf(b, "%d:%02d.%d", secs / 600, secs / 10 % 60, secs % 10); gTop.text(kMid, 252 - textWidth(kMid, b), 22, b, g.timeLeft && g.timeLeft < 600 ? UC_RED : UC_WHITE); } }
    // Comic action words pop in slightly tilted by staggering their height.
    int pop = g.pop.frames ? (int)(size_t)g.pop.text + g.pop.colour : 0;
    if (pop != lastPop) { lastPop = pop; gTop.fill(0, 48, 256, 36, 0); if (pop) { static const u8 col[3] = {UC_YELLOW, UC_CYAN, UC_ORANGE}; int w = textWidth(kBig, g.pop.text), x = 128 - w / 2; char c[2] = {0, 0}; for (int i = 0; g.pop.text[i]; i++) { c[0] = g.pop.text[i]; x = gTop.text(kBig, x, 50 + (i & 1) * 4, c, col[g.pop.colour]) - kBig.overlap; } } }
    if (debug && (n & 7) == 0) {
        const Player& p = g.p; char b[80]; int y = 88; auto line = [&](const char* s) { gTop.fill(0, y, 176, 13, UC_INK); gTop.text(kBody, 2, y + 1, s, UC_WHITE); y += 13; }; auto d = [](fx v) { return (int)(v * 10 >> 12); };
        struct mallinfo mi = mallinfo();
        sprintf(b, "%d fps  cpu %d%%  obj %d", fps, cpu, gStats.objects); line(b); sprintf(b, "poly %d vtx %d heap %dK", gStats.polygons, gStats.vertices, (int)mi.uordblks >> 10); line(b);
        sprintf(b, "pos %d %d %d", p.pos.x >> 12, p.pos.y >> 12, p.pos.z >> 12); line(b); sprintf(b, "vel %d %d %d  spd %d.%d", p.vel.x >> 12, p.vel.y >> 12, p.vel.z >> 12, d(p.speed()) / 10, d(p.speed()) % 10); line(b);
        sprintf(b, "%s %s chain %d", kStateNames[p.state], p.grounded ? "ground" : "air", p.chain); line(b); sprintf(b, "anchor %d cand %d piv %d", p.anchor, p.candidate, p.nPivots); line(b); sprintf(b, "rope %d.%d tension %d", d(p.rope) / 10, d(p.rope) % 10, p.tension >> 12); line(b);
    }
    if (!debug && lastDebug) gTop.fill(0, 88, 176, 92, 0);
    lastDebug = debug;
    if (has && !(dist < 6)) hudMarker(0, at, 0); else sprite(&oamMain, 0, 0, 0, 0, -1, true);
    if (g.sniffing) hudMarker(1, g.sniff, 1); else sprite(&oamMain, 1, 0, 0, 0, -1, true);
    for (int i = 0; i < 5; i++) sprite(&oamMain, 4 + i, 74 + i * 15, 177, i < g.health ? 8 : 9, -1, g.save.littleHero);
}

// ---------------------------------------------------------------- the Spooder Pod

static int podMode = -1; static const char* podTalk; static int podVals[8]; static const char* podDistrict;
void podInvalidate() { podMode = -1; podTalk = nullptr; podDistrict = nullptr; for (int& v : podVals) v = -999; }
static const char* districtAt(Vec p) {
    if (!overLand(p.x, p.z)) return "NEW SPOON HARBOUR";
    switch (kDistrict[cellOf(p.z) * CELLS + cellOf(p.x)]) { case 'C': return "SPOON CENTRAL"; case 'S': return "ALFRED HEIGHTS"; case 'P': return "MOONLIGHT GARDENS"; case 'I': return "INDUSTRIAL ESTATE"; case 'H': return "CRUMB HARBOUR"; case 'L': return "LUNAR PRECINCT"; }
    return "NEW SPOON CITY";
}
static void drawTalk(const Dialogue& d) {
    static const u8 face[SP_COUNT] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    gPod.box(2, 126, 249, 60, UC_NAVY, UC_INK, UC_DARK); gPod.fill(6, 130, 52, 52, UC_INK); const u8* s = portrait(face[d.who]);
    for (int y = 0; y < 48; y++) memcpy(podPx + (132 + y) * 256 + 8, s + y * 48, 48);
    gPod.text(kMid, 63, 129, kSpeakerNames[d.who], UC_YELLOW); gPod.textWrapped(kBody, 63, 146, 184, d.text, UC_WHITE);
}
void podUpdate(const Game& g, bool full) {
    const Player& p = g.p; char b[32]; int mode = full ? 1 : 0;
    if (mode != podMode) { podInvalidate(); podMode = mode; dmaCopy(podArt, BG_PALETTE_SUB + 16, 480); dmaCopy(podArt + 480 + mode * 49152, bgGetGfxPtr(bgPodArt), 49152); gPod.clear(); }
    int size = full ? 192 : 160, ox = full ? 0 : 5, oy = full ? 0 : 27;
    if (full) {
        if (podVals[0] == -999) { podVals[0] = 0; static const char* const nm[LM_COUNT] = {"Home", "Big Spoon", "Nugget", "Longlegs", "Tower", "Pigeons", "Bridge", "Lab"}; for (int i = 0; i < LM_COUNT; i++) gPod.textC(kBody, clampv((int)((s64)kLandmarks[i].x * size / CITY), 24, 168), (int)((s64)kLandmarks[i].z * size / CITY) + (i == LM_BRIDGE ? -16 : 4), nm[i], UC_WHITE); 
            const char* const rows[3] = {"ROCKS", "NUGGETS", "SOCKS"}; for (int i = 0; i < 3; i++) { gPod.textC(kMid, 224, 8 + i * 42, rows[i], UC_YELLOW); sprintf(b, "%d/%d", g.counts[i], g.totalItems(i)); gPod.textC(kMid, 224, 26 + i * 42, b, UC_WHITE); } gPod.textC(kMid, 224, 140, "GOOD", UC_CYAN); gPod.textC(kMid, 224, 154, "DEEDS", UC_CYAN); sprintf(b, "%d", g.save.incidents); gPod.textC(kMid, 224, 170, b, UC_WHITE); }
    } else {
        const char* ds = districtAt(p.pos); if (ds != podDistrict) { podDistrict = ds; gPod.fill(0, 0, 256, 20, 0); gPod.text(kMid, 5, 1, ds, UC_WHITE); gPod.text(kMid, 252 - textWidth(kMid, "SPOODER POD"), 1, "SPOODER POD", UC_YELLOW); }
        int sp = (int)((s64)p.speed() * 36 / 10 >> 12) / 2 * 2; if (sp != podVals[0]) { podVals[0] = sp; gPod.fill(174, 26, 78, 38, 0); sprintf(b, "%d", sp); gPod.textC(kBig, 204, 28, b, sp > 90 ? UC_ORANGE : UC_WHITE); gPod.text(kBody, 226, 50, "km/h", UC_CYAN); }
        if (p.chain != podVals[1] || p.trickMult != podVals[2] || g.counts[0] != podVals[3] || g.counts[1] != podVals[4] || g.counts[2] != podVals[5]) {
            podVals[1] = p.chain; podVals[2] = p.trickMult; podVals[3] = g.counts[0]; podVals[4] = g.counts[1]; podVals[5] = g.counts[2]; gPod.fill(174, 72, 78, 45, 0);
            sprintf(b, "SWINGS %d", p.chain); gPod.text(kMid, 176, 72, b, UC_YELLOW); sprintf(b, "TRICK x%d", p.trickMult); gPod.text(kMid, 176, 87, b, UC_CYAN); sprintf(b, "%d  %d  %d", g.counts[0], g.counts[1], g.counts[2]); gPod.text(kMid, 176, 102, b, UC_WHITE);
        }
        const char* t = g.nTalk ? g.talk[0].text : nullptr;
        if (t != podTalk) { podTalk = t; gPod.fill(0, 124, 256, 68, 0); if (t) drawTalk(g.talk[0]); }
    }
    auto mp = [&](int id, Vec v, int gfx, bool show, int aff = -1) { int x = ox + (int)((s64)clampv(v.x, 0, CITY) * size / CITY) - 8, y = oy + (int)((s64)clampv(v.z, 0, CITY) * size / CITY) - 8; if (g.nTalk && !full && y > 112) show = false; sprite(&oamSub, id, x, y, gfx, aff, !show); };
    oamRotateScale(&oamSub, 0, (TURN / 2 - p.yaw), 256, 256); mp(0, p.pos, 4, true, 0);
    bool blink = (g.frame >> 4) & 1, mission = g.hasTarget && (g.mission || g.race >= 0);
    mp(1, mission ? g.target : g.offerAt, mission ? 5 : 7, (mission || g.offer) && blink); mp(2, g.sniff, 6, g.sniffing && blink);
    for (int i = 0; i < RACE_COUNT; i++) mp(3 + i, kRaces[i].rings[0], 6, g.race < 0 && !g.mission);
}

// ---------------------------------------------------------------- menus

int menuRun(const char* title, MenuItem* it, int n, int row, void (*frame)(), int (*adjust)(int, int)) {
    int h = n > 5 ? 24 : 27, top = 34 + (150 - n * h) / 2; bool redraw = true; oamClear(&oamSub, 0, 128);
    for (;;) {
        if (redraw) {
            gPod.clear(); if (title[0]) { gPod.fill(0, 0, 256, 29, UC_ORANGE); gPod.fill(0, 29, 256, 2, UC_INK); gPod.textC(kBig, 128, 0, title, UC_YELLOW); }
            for (int i = 0; i < n; i++) { bool s = i == row; gPod.box(24 + (s ? -4 : 0), top + i * h, 208 + (s ? 8 : 0), h - 4, s ? UC_ORANGE : it[i].colour ? it[i].colour : (int)UC_NAVY2, s ? UC_WHITE : UC_INK); gPod.textC(kMid, 128, top + i * h + (h - 4 - kMid.h) / 2, it[i].text, s ? UC_WHITE : UC_CREAM); }
            redraw = false;
        }
        swiWaitForVBlank(); uiFlush(); oamUpdate(&oamSub); bgUpdate(); audioTick(); if (frame) frame();
        scanKeys(); u32 d = keysDown(); int act = 0;
        if (d & KEY_DOWN) { row = (row + 1) % n; redraw = true; sfx(SND_MENU); } if (d & KEY_UP) { row = (row + n - 1) % n; redraw = true; sfx(SND_MENU); }
        if (d & (KEY_A | KEY_START)) act = 1;
        if (d & KEY_TOUCH) { touchPosition t; touchRead(&t); int r = (t.py - top) / h; if (t.py >= top && r >= 0 && r < n && t.px > 16 && t.px < 240) { row = r; redraw = true; act = t.px < 70 && adjust ? 3 : 1; } }
        if (adjust && (d & (KEY_LEFT | KEY_RIGHT))) act = d & KEY_LEFT ? 3 : 2;
        if (act) { sfx(SND_SELECT); if (adjust && adjust(row, act == 3 ? -1 : 1)) { redraw = true; continue; } if (act == 1) return row; }
        if (d & KEY_B) { sfx(SND_MENU); return -1; }
    }
}
