#include "rendering/renderer.h"
#include "rendering/gfx.h"
#include "rendering/city_mesh.h"
#include "models.h"
#include "textures.h"
#include "tex_vram_bin.h"
#include "tex_pal_bin.h"
#include "sky_bin.h"
#include "ui/ui.h"
#include <malloc.h>

RenderStats gStats;
static int bgSky; static Vec camP, camR, camU, camF; static u32 tick;
constexpr fx TAN_Y = F(0.5774), TAN_X = F(0.7698);                    // 60 degree vertical field of view
constexpr fx NEAR = F(0.3), FAR = F(420), DRAW = F(205);

void vramLoadTextures() {
    vramSetBankA(VRAM_A_LCD); vramSetBankF(VRAM_F_LCD);
    decompress(tex_vram_bin, VRAM_A, LZ77Vram); dmaCopy(tex_pal_bin, VRAM_F, tex_pal_bin_size);
    vramSetBankA(VRAM_A_TEXTURE_SLOT0); vramSetBankF(VRAM_F_TEX_PALETTE_SLOT0);
}

void videoGameplay() {
    videoSetMode(MODE_5_3D); vramSetBankB(VRAM_B_MAIN_BG_0x06000000); vramSetBankD(VRAM_D_LCD);
    videoSetModeSub(MODE_5_2D); vramSetBankC(VRAM_C_SUB_BG); vramSetBankG(VRAM_G_MAIN_SPRITE); vramSetBankI(VRAM_I_SUB_SPRITE);
    glInit(); vramLoadTextures();
    glEnable(GL_TEXTURE_2D | GL_BLEND | GL_OUTLINE | GL_FOG | GL_FOG_ONLY_ALPHA | GL_ANTIALIAS);
    glClearColor(0, 0, 0, 0); glClearPolyID(63); glClearDepth(GL_MAX_DEPTH); glClearFogEnable(false);
    glViewport(0, 0, 255, 191);
    // Fog fades only alpha, so distant buildings dissolve into the 2D sky behind them.
    glFogShift(5); glFogColor(0, 0, 0, 0); glFogOffset(110 * 8);
    for (int i = 0; i < 32; i++) { int v = i * 128 / 23; glFogDensity(i, v > 127 ? 127 : v); }
    for (int i = 0; i < 8; i++) glSetOutlineColor(i, i == 0 ? RGB15(1, 1, 2) : RGB15(3, 3, 8));
    REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG0 | BLEND_DST_BG3 | BLEND_DST_BACKDROP; REG_BLDALPHA = 0x1010;
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspectivef32(DEG(60), F(256.0 / 192), NEAR, FAR);
    glMatrixMode(GL_MODELVIEW);
    bgSetPriority(0, 1);
    bgSky = bgInit(3, BgType_Bmp8, BgSize_B8_256x256, 4, 0); bgSetPriority(bgSky, 3);
    u8* b = (u8*)malloc(96 + 65536); decompress(sky_bin, b, LZ77);
    DC_FlushRange(b, 96 + 65536); dmaCopy(b + 96, bgGetGfxPtr(bgSky), 65536);
    dmaCopy(b, BG_PALETTE + 16, 96); BG_PALETTE[0] = ((u16*)b)[b[96 + 255 * 256] - 16];     // backdrop continues the horizon haze
    free(b);
    uiGameplay();
}
void videoStills() {
    videoSetMode(MODE_5_2D); vramSetBankD(VRAM_D_MAIN_BG_0x06020000); vramSetBankB(VRAM_B_MAIN_BG_0x06000000);
    videoSetModeSub(MODE_5_2D); vramSetBankC(VRAM_C_SUB_BG); vramSetBankI(VRAM_I_SUB_SPRITE); REG_BLDCNT = 0;
    uiStills();
}

static inline Vec rel(Vec p) { return p - camP; }
static bool sphereVisible(Vec d, fx r) {
    fx z = dot(d, camF); if (z < -r || z > DRAW + r) return false;
    fx x = iabs(dot(d, camR)), y = iabs(dot(d, camU));
    return x - mul(z, TAN_X) < mul(r, F(1.27)) && y - mul(z, TAN_Y) < mul(r, F(1.16));
}
bool projectPoint(Vec p, int* sx, int* sy) {
    Vec d = rel(p); fx z = dot(d, camF), x = dot(d, camR), y = dot(d, camU); bool front = z > F(.5);
    if (!front) { *sx = x > 0 ? 9999 : -9999; *sy = 96; return false; }
    *sx = 128 + (div6432((s64)x * 128 << 12, mul(z, TAN_X)) >> 12); *sy = 96 - (div6432((s64)y * 96 << 12, mul(z, TAN_Y)) >> 12); return true;
}

static void drawCity() {
    int n = 0; constexpr u32 S = F(16); u32 water = tick;
    (void)water;
    for (int i = 0; i < kCityObjCount; i++) {
        const CityObj& o = kCityObjs[i]; Vec d = rel(o.c);
        fx r = tmax(o.hx, o.hz) + (tmin(o.hx, o.hz) >> 1);              // horizontal radius, conservative
        fx z = (fx)(((s64)d.x * camF.x + (s64)d.z * camF.z) >> 12);
        if (iabs(d.x) > DRAW + r || iabs(d.z) > DRAW + r) continue;
        if (!sphereVisible(d, r + o.hy)) continue;
        // Second test on the ground plane: tall towers have big spheres but narrow footprints.
        fx x = iabs((fx)(((s64)d.x * camR.x + (s64)d.z * camR.z) >> 12)); fx fl = tmax(lengthXZ(camF), F(.5));
        if (x - mul(fdiv(z, fl) + mul(o.hy, F(.5)), TAN_X) > mul(r, F(1.27))) continue;
        fx dist = tmax(iabs(d.x) - o.hx, 0) + tmax(iabs(d.z) - o.hz, 0);
        u32 list = dist < (fx)o.hiDist * ONE ? o.hi : o.lo; if (!list) continue;
        glPushMatrix(); glTranslatef32(o.ox - camP.x, -camP.y, o.oz - camP.z); glScalef32(S, S, S); glCallList(kCityDL + list); glPopMatrix(1); n++;
    }
    gStats.objects = n;
}

// A camera-facing textured quad.
static void billboard(Vec at, fx r, u32 tex, u32 pal, u16 col, u32 fmt, int texSize) {
    Vec d = rel(at); glPushMatrix(); glTranslatef32(d.x, d.y, d.z); glScalef32(r, r, r); glPolyFmt(fmt); gxTex(tex, pal); glColor(col);
    Vec a = camR, b = camU; glBegin(GL_QUADS);
    GFX_TEX_COORD = TEXTURE_PACK(0, inttot16(texSize)); gxVert(Vec{0,0,0} - a - b); GFX_TEX_COORD = TEXTURE_PACK(inttot16(texSize), inttot16(texSize)); gxVert(a - b);
    GFX_TEX_COORD = TEXTURE_PACK(inttot16(texSize), 0); gxVert(a + b); GFX_TEX_COORD = TEXTURE_PACK(0, 0); gxVert(b - a); glPopMatrix(1);
}
// A ribbon between two points that keeps a readable width at any distance.
static void ribbon(Vec a, Vec b, fx w, u16 col) {
    Vec A = rel(a), B = rel(b), d = B - A;
    auto side = [&](Vec p) { Vec n = {(fx)(((s64)d.y * p.z - (s64)d.z * p.y) >> 12), (fx)(((s64)d.z * p.x - (s64)d.x * p.z) >> 12), (fx)(((s64)d.x * p.y - (s64)d.y * p.x) >> 12)}; fx l = length(n); return l ? scaled(n, w + (fx)(((s64)length(p) * 14) >> 12), l) : Vec{0, w, 0}; };
    Vec sa = side(A), sb = side(B); glPushMatrix(); glScalef32(F(64), F(64), F(64)); glColor(col); glBegin(GL_QUADS);
    gxVert(A - sa, 6); gxVert(A + sa, 6); gxVert(B + sb, 6); gxVert(B - sb, 6); glPopMatrix(1);
}
static void silk(Vec from, Vec to, fx slack) {
    if (slack < F(.3)) { ribbon(from, to, F(.035), RGB15(29, 31, 31)); return; }
    Vec prev = from; fx sag = tmin(slack >> 1, F(4));
    for (int i = 1; i <= 5; i++) { fx t = ONE * i / 5; Vec q = lerp(from, to, t); q.y -= mul(sag, mul(t, ONE - t) * 4); ribbon(prev, q, F(.035), RGB15(29, 31, 31)); prev = q; }
}
static void model(const u32* dl, Vec at, s32 yaw, fx scale = ONE, s32 pitch = 0) {
    Vec d = rel(at); glPushMatrix(); glTranslatef32(d.x, d.y, d.z); if (yaw) glRotateYi(yaw); if (pitch) glRotateXi(pitch); if (scale != ONE) glScalef32(scale, scale, scale); glCallList(dl); glPopMatrix(1);
}
static bool nearCam(Vec p, fx r) { Vec d = rel(p); return iabs(d.x) < r && iabs(d.z) < r && sphereVisible(d, F(3)); }

static void shadow(Vec p, fx r) {
    fx y = floorBelow(p.x, p.z, p.y + F(.4)); if (y <= SEA_LEVEL) return;
    fx h = p.y - y; int a = 17 - (h >> 14); if (a < 5) a = 5; r += h >> 6;
    Vec d = rel({p.x, y + F(.07), p.z}); glPushMatrix(); glTranslatef32(d.x, d.y, d.z); glScalef32(r, ONE, r); glPolyFmt(POLY_ALPHA(a) | POLY_ID(41) | POLY_CULL_NONE); gxTex(0, 0); glColor(RGB15(1, 1, 4)); glBegin(GL_TRIANGLES);
    for (int i = 0; i < 8; i++) { s32 u = i * TURN / 8, v = u + TURN / 8; glVertex3v16(0, 0, 0); glVertex3v16(fsin(u), 0, fcos(u)); glVertex3v16(fsin(v), 0, fcos(v)); }
    glPopMatrix(1);
}

static void drawTraffic() {
    static const u32* const cars[3] = {mdl_car0, mdl_car1, mdl_car2};
    for (int i = 0; i < 20; i++) {
        bool ns = i & 1; int line = 1 + (i >> 1) % (ns ? 5 : 7); bool fwd = (i >> 2) & 1; fx span = ns ? CITY : F(384);
        s64 run = (s64)tick * (F(.13) + (i * 37 % 11) * 40) + (s64)i * F(83); fx s = (fx)(run % span); if (!fwd) s = span - s;
        fx lane = ((fx)line << CELL_SHIFT) + (ns == fwd ? F(3) : -F(3)); Vec p = ns ? Vec{lane, 0, s} : Vec{s, 0, lane};
        if (nearCam(p, F(95))) model(cars[i % 3], p, ns ? (fwd ? 0 : TURN / 2) : (fwd ? TURN / 4 : -TURN / 4));
    }
}

static void drawObjects(const Game& g) {
    static const u32* const items[ITEM_KINDS] = {mdl_rock, mdl_nugget_item, mdl_sock}; s32 spin = tick * 280; int glows = 0;
    for (int i = 0; i < kItemCount; i++) {
        const Item& it = kItems[i]; if (iabs(it.p.x - camP.x) > F(80) || iabs(it.p.z - camP.z) > F(80) || g.taken(i)) continue;
        if (!sphereVisible(rel(it.p), F(2))) continue;
        Vec p = it.p; p.y += fsin(spin + i * 900) >> 3; model(items[it.kind], p, spin + i * 4000, F(1.3));
        if (glows++ < 8) billboard(p, F(1.5), TEX_GLOW, PAL_GLOW, RGB15(31, 31, 31), POLY_ALPHA(14) | POLY_ID(42) | POLY_CULL_NONE, 32);
    }
    if (g.mission && g.mission->steps[g.stepNo].type == S_NUGGET) model(mdl_nugget_item, {g.target.x, g.target.y + F(1.2), g.target.z}, spin, F(1.6));
    if (g.propVisible) {
        if (g.propKind == S_CAT) { model(mdl_cat, g.prop, g.carrying ? g.propYaw : spin / 6, F(1.5)); }
        else if (g.propKind == S_BALLOON) model(mdl_balloon, g.prop, spin / 3, F(1.8));
        else if (g.propKind == S_TROLLEY) model(mdl_trolley, g.prop, g.propYaw + (fsin(tick * 2600) >> 3), F(1.6));
    }
    for (const Foe& f : g.foes) {
        if (f.state == FOE_NONE || !nearCam(f.pos, F(90))) continue;
        if (f.pigeon) { s32 w = fsin(tick * 3600 + f.home.x) * 2; Vec d = rel(f.pos); glPushMatrix(); glTranslatef32(d.x, d.y, d.z); glRotateYi(f.yaw); glScalef32(F(1.7), F(1.7), F(1.7)); glCallList(mdl_pigeon); glPushMatrix(); glRotateZi(w); glCallList(mdl_wing); glPopMatrix(1); glRotateYi(TURN / 2); glRotateZi(w); glCallList(mdl_wing); glPopMatrix(1); continue; }
        shadow(f.pos, F(.55));
        if (f.state == FOE_WRAPPED) { Vec p = f.pos; p.y += iabs(fsin(tick * 1500)) >> 4; model(mdl_cocoon, p, f.yaw, ONE, 0); continue; }
        s32 tilt = f.state == FOE_HIT ? DEG(-24) : f.state == FOE_STUCK ? (fsin(tick * 2400) >> 2) : 0, sw = f.state == FOE_CHASE ? fsin(tick * 1100) >> 1 : 0;
        s32 arm = f.state == FOE_WINDUP ? DEG(-165) : f.state == FOE_STUCK ? DEG(-90) : DEG(-20);
        Vec d = rel(f.pos); glPushMatrix(); glTranslatef32(d.x, d.y, d.z); glRotateYi(f.yaw); if (tilt) glRotateXi(tilt); glCallList(mdl_goon);
        for (int s = -1; s <= 1; s += 2) { glPushMatrix(); glTranslatef32(s * F(.4), F(1.12), 0); glRotateXi(arm + sw * s); glCallList(mdl_goon_arm); glPopMatrix(1); }
        glPopMatrix(1);
        if (f.state == FOE_WINDUP) billboard({f.pos.x, f.pos.y + F(2.5), f.pos.z}, F(.7), TEX_GLOW, PAL_GLOW, RGB15(31, 12, 6), POLY_ALPHA(31) | POLY_ID(43) | POLY_CULL_NONE, 32);
    }
}

static void drawMarkers(const Game& g) {
    if (g.race >= 0) {
        const Race& r = kRaces[g.race];
        for (int k = g.ring; k < g.ring + 2 && k < r.n; k++) { Vec a = r.rings[k], b = r.rings[k ? k - 1 : 1]; model(mdl_ring, a, fatan2(a.x - b.x, a.z - b.z), k == g.ring ? F(1.35) : F(1.0)); }
    } else if (!g.mission) for (const Race& r : kRaces) if (sphereVisible(rel(r.rings[0]), F(4))) model(mdl_ring, r.rings[0], tick * 180, F(1.25));
    Vec b; bool on = false;
    if (g.mission && g.hasTarget && g.mission->steps[g.stepNo].type != S_FIGHT && !(g.propVisible && !g.carrying)) { b = g.target; on = true; } else if (!g.mission && g.offer && g.race < 0) { b = g.offerAt; on = true; }
    if (on && sphereVisible(rel(b), F(12))) model(mdl_beacon, b, tick * 90, F(1.5) + (fsin(tick * 500) >> 4));
}

static void speedLines(fx sp) {
    if (sp < F(24)) return;
    int n = tmin((sp - F(24)) / F(1.6), 14); u32 h = (tick >> 1) * 2654435761u; glPolyFmt(POLY_ALPHA(10) | POLY_ID(44) | POLY_CULL_NONE); gxTex(0, 0); glColor(RGB15(31, 31, 31)); glBegin(GL_TRIANGLES);
    for (int i = 0; i < n; i++) {
        h = h * 1664525u + 1013904223u; s32 a = (h >> 9) & (TURN - 1); fx c = fcos(a), s = fsin(a); fx r0 = F(.62) + ((h >> 3) & 511), r1 = r0 + F(.5);
        auto pt = [&](fx r, fx o) { Vec v = camF + camR * (mul(mul(c, r) - mul(s, o), TAN_X)) + camU * (mul(mul(s, r) + mul(c, o), TAN_X)); gxVert(v); };
        pt(r0, 0); pt(r1, F(.012)); pt(r1, -F(.012));
    }
}

static void drawDebug(const Game& g) {
    glPolyFmt(POLY_ALPHA(31) | POLY_ID(45) | POLY_CULL_NONE); gxTex(0, 0); const Player& p = g.p;
    Vec c = p.pos; c.y += F(.8); ribbon(c, c + p.vel * F(.25), F(.03), RGB15(31, 6, 6));                              // velocity
    ribbon({c.x, floorBelow(c.x, c.z, c.y), c.z}, c, F(.02), RGB15(6, 31, 6));                                      // ground detection
    const Box* b[24]; int n = gatherBoxes(p.pos - Vec{F(9), F(9), F(9)}, p.pos + Vec{F(9), F(9), F(9)}, b, 12);       // collision bounds
    for (int i = 0; i < n; i++) { const Box& q = *b[i]; Vec v[4] = {{q.x0, q.y1, q.z0}, {q.x1, q.y1, q.z0}, {q.x1, q.y1, q.z1}, {q.x0, q.y1, q.z1}}; for (int k = 0; k < 4; k++) { ribbon(v[k], v[(k + 1) & 3], F(.03), RGB15(31, 0, 31)); ribbon(v[k], {v[k].x, q.y0, v[k].z}, F(.03), RGB15(20, 0, 20)); } }
    int cell = cellOf(p.pos.z) * CELLS + cellOf(p.pos.x); fx x0 = (p.pos.x >> CELL_SHIFT) << CELL_SHIFT, z0 = (p.pos.z >> CELL_SHIFT) << CELL_SHIFT, s = F(64), y = F(.3);
    ribbon({x0, y, z0}, {x0 + s, y, z0}, F(.05), RGB15(0, 31, 31)); ribbon({x0, y, z0}, {x0, y, z0 + s}, F(.05), RGB15(0, 31, 31)); ribbon({x0 + s, y, z0}, {x0 + s, y, z0 + s}, F(.05), RGB15(0, 31, 31)); ribbon({x0, y, z0 + s}, {x0 + s, y, z0 + s}, F(.05), RGB15(0, 31, 31));      // spatial cell
    int shown = 0; for (int i = gWorld.cellAnchorStart[cell]; i < gWorld.cellAnchorStart[cell + 1] && shown < 60; i++) { Vec a = anchorPos(gWorld.anchors[i]); if (sphereVisible(rel(a), F(1))) { ribbon(a - Vec{0, F(.4), 0}, a + Vec{0, F(.4), 0}, F(.12), i == p.candidate || i == p.anchor ? RGB15(31, 31, 0) : RGB15(0, 20, 31)); shown++; } }
    ribbon(g.cam.target, g.cam.target + yawDir(g.cam.yaw) * F(1), F(.02), RGB15(31, 16, 0));                          // camera target
}

void renderWorld(const Game& g, bool debug) {
    tick++; const Camera& c = g.cam; const Player& p = g.p;
    camP = c.pos; fx cp = fcos(c.pitch), sy = fsin(c.yaw), cy = fcos(c.yaw), spi = fsin(c.pitch);
    camF = {mul(sy, cp), -spi, mul(cy, cp)}; camR = {-cy, 0, sy}; camU = {mul(sy, spi), cp, mul(cy, spi)};
    // Sky: scroll with yaw and pitch. The painted horizon is at row 190.
    int hz = 96 - (fdiv(spi, tmax(cp, F(.3))) * 166 >> 12); bgSetScroll(bgSky, (-c.yaw * 1024 / TURN) & 255, clampv(190 - hz, 0, 250));

    glMatrixMode(GL_MODELVIEW); glResetMatrixStack(); glLoadIdentity();
    m4x3 m; m.m[0] = camR.x; m.m[1] = camU.x; m.m[2] = -camF.x; m.m[3] = camR.y; m.m[4] = camU.y; m.m[5] = -camF.y; m.m[6] = camR.z; m.m[7] = camU.z; m.m[8] = -camF.z; m.m[9] = m.m[10] = m.m[11] = 0;
    glLoadMatrix4x3(&m);
    glLight(0, RGB15(31, 30, 25), floattov10(-.55), floattov10(-.62), floattov10(.5)); glLight(1, RGB15(9, 9, 18), floattov10(.6), floattov10(-.1), floattov10(-.7));
    drawCity(); drawTraffic(); drawObjects(g);

    bool hide = c.shown < F(1.5) || (g.invuln & 4);
    if (!hide) drawHero(p, &g, rel(p.pos));
    shadow(p.pos, F(.6));

    glPolyFmt(POLY_ALPHA(31) | POLY_ID(6) | POLY_CULL_NONE); gxTex(0, 0);
    if (p.state == ST_SWING && p.nPivots) {
        // From the raised glove to the last pivot, then along the bends to the real anchor.
        Vec h = p.hand(), last = p.pivot[p.nPivots - 1], d = last - h; fx l = length(d); Vec from = l > F(1) ? h + scaled(d, F(.55), l) : h;
        silk(from, last, p.rope - l); for (int i = p.nPivots - 1; i > 0; i--) ribbon(p.pivot[i], p.pivot[i - 1], F(.035), RGB15(29, 31, 31));
    }
    if (p.state == ST_ZIP) silk(p.hand(), p.zipTo, 0);
    if (g.silkFrames) ribbon(p.hand(), g.silkTo, F(.05), RGB15(31, 31, 31));
    drawMarkers(g);
    // The moon he is trying not to lose. Drawn past the fog so nothing dissolves it.
    billboard(camP + Vec{F(175), F(118), F(-160)}, F(48), TEX_MOON, PAL_MOON, RGB15(31, 31, 31), POLY_ALPHA(31) | POLY_ID(62) | POLY_CULL_NONE, 128);
    if (p.candidate >= 0 && p.state != ST_GROUND) billboard(anchorPos(gWorld.anchors[p.candidate]), F(.7), TEX_GLOW_CYAN, PAL_GLOW_CYAN, RGB15(31, 31, 31), POLY_ALPHA(16) | POLY_ID(46) | POLY_CULL_NONE, 16);
    if (p.state == ST_SWING && p.anchor >= 0) billboard(p.pivot[0], F(.8), TEX_GLOW_WHITE, PAL_GLOW_WHITE, RGB15(31, 31, 31), POLY_ALPHA(26) | POLY_ID(46) | POLY_CULL_NONE, 16);
    if (p.charging && p.chargeFrames > 12) billboard({p.pos.x, p.pos.y + F(.7), p.pos.z}, F(.8) + p.chargeFrames * 40, TEX_GLOW, PAL_GLOW, RGB15(31, 31, 31), POLY_ALPHA(16) | POLY_ID(47) | POLY_CULL_NONE, 32);
    speedLines(p.speed());
    if (debug) drawDebug(g);
    glGetInt(GL_GET_POLYGON_RAM_COUNT, &gStats.polygons); glGetInt(GL_GET_VERTEX_RAM_COUNT, &gStats.vertices);
    glFlush(GL_WBUFFERING | GL_TRANS_MANUALSORT);
}
