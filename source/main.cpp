// Spooder Moon: The Great Lunar Heist. A Synth Centric production.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "audio/audio.h"
#include "comics/comic.h"
#include "missions/game.h"
#include "rendering/renderer.h"
#include "save/saveio.h"
#include "title_bottom_bin.h"
#include "title_top_bin.h"
#include "ui/ui.h"

static Game game; static SaveData save; static bool canSave; static volatile u32 vblanks;
static void onVBlank() { vblanks++; }

// Read by the automated emulator tests; see tools/emu/play.py.
struct Telemetry { u32 magic; u32 mode, frame, vblank, cpuPercent, state; s32 pos[3], vel[3]; s32 yaw, camYaw; u32 swings, chain, polygons, vertices, objects, mission, stepNo, events; Game* game; Vec* where; Vec* goal; Foe* foes; u16* story; const Mission** current; } gTelemetry __attribute__((used)) = {0x53504D4E};

static void playSounds(const Game& g, u32 pe, u32 ge) {
    const Player& p = g.p;
    if (pe & EV_MOONJUMP) sfx(SND_MOONJUMP); else if (pe & EV_JUMP) sfx(SND_JUMP);
    if (pe & EV_ATTACH) sfx(SND_ATTACH, 255, 960 + g.rng.s % 128); if (pe & EV_RELEASE) sfx(SND_RELEASE, 200);
    if (pe & EV_HEAVY) sfx(SND_HEAVY); else if (pe & EV_LAND) sfx(SND_LAND, 200);
    if (pe & EV_TRICK) sfx(SND_TRICK); if (pe & EV_ZIP) sfx(SND_ZIP); if (pe & EV_FLOAT) sfx(SND_FLOAT); if (pe & EV_SPLASH) sfx(SND_SPLASH);
    if (pe & EV_BUMP) sfx(SND_LAND, 160, 1400); if (pe & (EV_WALLRUN | EV_CRAWL | EV_VAULT)) sfx(SND_STEP); if (pe & (EV_NOANCHOR | EV_NOENERGY)) sfx(SND_MENU, 120, 700);
    if (ge & GE_ROCK) sfx(SND_ROCK); if (ge & GE_NUGGET) sfx(SND_NUGGET); if (ge & GE_SOCK) sfx(SND_NUGGET, 255, 760); if (ge & GE_RING) sfx(SND_RING); if (ge & (GE_MISSION | GE_RACE_END)) sfx(SND_SUCCESS); else if (ge & (GE_STEP | GE_RACE_START)) sfx(SND_SELECT);
    if (ge & GE_PUNCH) sfx(SND_PUNCH); if (ge & GE_HIT) sfx(SND_IMPACT); if (ge & GE_SILKSHOT) sfx(SND_ATTACH, 220, 1300); if (ge & GE_HURT) sfx(SND_HURT); if (ge & GE_TALK) sfx(SND_TALK, 170); if (ge & GE_FAIL) sfx(SND_HURT, 200, 700); if (ge & GE_NEWINCIDENT) sfx(SND_RING, 200, 800);
    if (p.state == ST_GROUND && lengthXZ(p.vel) > F(2) && p.tick % (lengthXZ(p.vel) > F(7) ? 15 : 24) == 0) sfx(SND_STEP, 110, 900 + g.rng.s % 200);
    if (p.state == ST_SWING && p.tension > F(70) && p.tick % 50 == 0) sfx(SND_CREAK, 90, 900 + g.rng.s % 256);
}

// ---------------------------------------------------------------- menus

static void optionText(MenuItem* m, const SaveData& s) {
    auto bar = [](char* o, const char* n, int v) { sprintf(o, "%s  <%d>", n, v); };
    sprintf(m[0].text, "MODE:  %s", s.littleHero ? "LITTLE HERO" : "STANDARD"); bar(m[1].text, "MUSIC", s.musicVol); bar(m[2].text, "EFFECTS", s.sfxVol); bar(m[3].text, "CAMERA SPEED", s.camSens); sprintf(m[4].text, "AUTO FORWARD:  %s", s.autoForward ? "ON" : "OFF"); strcpy(m[5].text, "DONE");
}
static MenuItem* optItems;
static int optAdjust(int r, int d) {
    if (r == 0) save.littleHero ^= 1; else if (r == 1) save.musicVol = clampv(save.musicVol + d, 0, 10); else if (r == 2) save.sfxVol = clampv(save.sfxVol + d, 0, 10); else if (r == 3) save.camSens = save.camSens + d > 5 ? 1 : save.camSens + d < 1 ? 5 : save.camSens + d; else if (r == 4) save.autoForward ^= 1; else return 0;
    audioVolumes(save.musicVol, save.sfxVol); optionText(optItems, save); return 1;
}
static void options() { MenuItem m[6] = {}; optItems = m; optionText(m, save); menuRun("OPTIONS", m, 6, 0, nullptr, optAdjust); if (canSave) saveStore(save); }

static int chooseMode() {
    MenuItem m[2] = {{"LITTLE HERO  (HOLD R TO FLY!)", UC_PURPLE}, {"STANDARD  (YOU DO THE FLYING)", UC_NAVY2}}; return menuRun("WHO IS PLAYING?", m, 2, 0, nullptr);
}
static void gallery() {
    MenuItem m[4] = {{"THE WHOLE COMIC", 0}, {"1.  AN ORDINARY BOY", 0}, {"2.  CRUNCH!", 0}, {"3.  I AM SPOODER MOON", 0}}; static const u8 a[4] = {0, 0, 4, 10}, b[4] = {13, 3, 9, 13};
    int r = menuRun("COMIC GALLERY", m, 4, 0, nullptr); if (r >= 0) { fade(0, -16, 8); comicPlay(a[r], b[r], save.autoComic); }
}
static void title() {
    for (bool fresh = true;; fresh = false) {
        setBrightness(3, -16); showImage(title_top_bin, true, false, false); showImage(title_bottom_bin, false, true, false); music(TUNE_TITLE); gTelemetry.mode = 1;
        if (fresh) {
            gPod.clear(); gPod.textWrapped(kMid, 20, 52, 216, "WITH GREAT POWER COMES ABSOLUTELY NO IDEA WHAT YOU'RE DOING.", UC_CREAM, UC_INK, true); gPod.textC(kBody, 128, 176, "A Synth Centric production", UC_CYAN); swiWaitForVBlank(); uiFlush(); fade(-16, 0, 16);
            for (int t = 0;; t++) { if (t % 32 == 0) { gPod.fill(0, 128, 256, 34, 0); if (t & 32) gPod.textC(kBig, 128, 128, "PRESS START", UC_YELLOW); } swiWaitForVBlank(); uiFlush(); scanKeys(); if (keysDown() & (KEY_START | KEY_A | KEY_TOUCH)) break; }
            sfx(SND_SELECT);
        } else setBrightness(3, 0);
        MenuItem m[4] = {{"PLAY", UC_PURPLE}, {"COMIC GALLERY", 0}, {"OPTIONS", 0}, {"", 0}}; snprintf(m[3].text, 30, "%s", canSave ? "SAVING IS ON" : "NO CARD: PROGRESS NOT SAVED"); int n = canSave ? 3 : 4;
        int r = menuRun("", m, n, 0, nullptr);
        if (r == 0) { if (!save.chosenMode) { int c = chooseMode(); if (c < 0) continue; save.littleHero = c == 0; save.chosenMode = 1; if (canSave) saveStore(save); } return; }
        if (r == 1) gallery(); else if (r == 2) options();
    }
}

// ---------------------------------------------------------------- play

// Returns when the player quits to the title.
static void play() {
    fade(0, -16, 10); videoGameplay(); game.begin(save); music(TUNE_CITY); setBrightness(3, -16); gTelemetry.mode = 2; gTelemetry.game = &game; gTelemetry.where = &game.p.pos; gTelemetry.goal = &game.target; gTelemetry.foes = game.foes; gTelemetry.story = &game.save.storyStep; gTelemetry.current = &game.mission;
    bool debug = false, fullMap = false; u32 last = vblanks, fpsMark = vblanks, frames = 0; int fps = 60, cpu = 0, bright = -16; bool dirtySave = false; Pad pad; u32 lateFlags = 0;
    cpuStartTiming(0); u32 t0 = 0;
    for (;;) {
        t0 = cpuGetTiming(); scanKeys(); u32 held = keysHeld(), down = keysDown(), up = keysUp(); touchPosition tp = {}; if (down & KEY_TOUCH) touchRead(&tp);
        u32 touch = 0;
        if (down & KEY_TOUCH) { if (game.nTalk && tp.py > 124) game.skipTalk(); else if (!fullMap && tp.px > 168 && tp.py > 120 && tp.py < 156) touch = PAD_X; else if (!fullMap && tp.px > 168 && tp.py >= 156) game.milo(); }
        if ((held & KEY_L) && (held & KEY_R) && (down & KEY_SELECT)) debug = !debug; else if (down & KEY_SELECT) { fullMap = !fullMap; sfx(SND_PAGE); }
        if (down & KEY_START) {
            audioWind(0); save = game.save; for (;;) {
                podInvalidate(); showImage(title_bottom_bin, false, true, false); MenuItem m[4] = {{"KEEP SWINGING", UC_PURPLE}, {"BACK TO ALFRED'S ROOF", 0}, {"OPTIONS", 0}, {"SAVE AND QUIT", 0}}; int r = menuRun("", m, 4, 0, nullptr);
                if (r == 2) { options(); game.save = save; game.applySettings(); continue; }
                if (r == 1) { Vec h = kLandmarks[LM_HOUSE]; game.p.reset({h.x, h.y + F(.5), h.z}, TURN / 2); game.cam.reset(game.p); }
                if (r == 3) { save = game.save; if (canSave) saveStore(save); fade(0, -16, 12); music(TUNE_NONE); videoStills(); return; }
                break;
            }
            podInvalidate(); last = vblanks; scanKeys(); continue;
        }
        // Fixed 60 Hz simulation: run as many ticks as vertical blanks have passed, so slow frames never slow the game down.
        int n = clampv((int)(vblanks - last), 1, 4); last = vblanks; u32 pe = 0, ge = 0;
        for (int i = 0; i < n; i++) { pad.held = (held & 0xFFF) | touch; pad.down = i ? 0 : (down & 0xFFF) | touch; pad.up = i ? 0 : up & 0xFFF; game.step(pad); pe |= game.p.events; ge |= game.events; }
        playSounds(game, pe, ge); audioWind(game.p.state == ST_GROUND ? 0 : game.p.speed()); audioIntensity(tmin(game.p.speed() >> 11, 100));
        renderWorld(game, debug); hudUpdate(game, debug, fps, cpu); podUpdate(game, fullMap);
        if (ge & GE_SAVE) dirtySave = true;
        if (dirtySave && canSave && game.p.state == ST_GROUND && lengthXZ(game.p.vel) < F(1)) { dirtySave = false; saveStore(game.save); }      // write only while standing still
        u32 used = cpuGetTiming() - t0; cpu = used / (BUS_CLOCK / 60 / 100); frames++; if (vblanks - fpsMark >= 60) { fps = frames * 60 / (vblanks - fpsMark); frames = 0; fpsMark = vblanks; }
        Telemetry& t = gTelemetry; const Player& p = game.p; t.frame++; t.vblank = vblanks; t.cpuPercent = cpu; t.state = p.state; memcpy(t.pos, &p.pos, 12); memcpy(t.vel, &p.vel, 12); t.yaw = p.yaw; t.camYaw = game.cam.yaw; t.swings = p.swings; t.chain = p.chain; t.polygons = gStats.polygons; t.vertices = gStats.vertices; t.objects = gStats.objects; t.mission = game.save.storyStep; t.stepNo = game.stepNo; t.events |= pe; DC_FlushRange(&t, sizeof t);
        (void)lateFlags;
        swiWaitForVBlank(); if (bright < 0) setBrightness(3, bright += 2);
        uiFlush(); oamUpdate(&oamMain); oamUpdate(&oamSub); bgUpdate();
    }
}

int main() {
    defaultExceptionHandler(); powerOn(POWER_ALL); lcdMainOnTop(); irqSet(IRQ_VBLANK, onVBlank); setBrightness(3, -16);
    worldInit(); audioInit(); canSave = saveMount(); saveLoad(save); audioVolumes(save.musicVol, save.sfxVol);
    videoStills();
    if (!save.seenIntro) { comicPlay(0, PANEL_COUNT - 1, false); save.seenIntro = 1; if (canSave) saveStore(save); }
    for (;;) { title(); play(); }
}
