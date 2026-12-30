// The articulated hero. Poses are procedural: each state supplies joint angles, and the
// current pose eases towards them, so every transition blends.
#include "rendering/gfx.h"
#include "rendering/renderer.h"
#include "models.h"

enum { J_ARM_L, J_ELB_L, J_ARM_R, J_ELB_R, J_LEG_L, J_KNEE_L, J_LEG_R, J_KNEE_R, J_SPREAD_L, J_SPREAD_R, J_TORSO, J_HEAD, J_HEADY, J_LEAN, J_BANK, J_SPIN, J_CROUCH, J_CAPE0, J_CAPE1, J_LEGSPREAD, J_COUNT };
static s32 cur[J_COUNT]; static s32 phase, spin; static int idleTime;
#define D(x) DEG(x)
static inline void rx(s32 a) { if (a) glRotateXi(a); }
static inline void ry(s32 a) { if (a) glRotateYi(a); }
static inline void rz(s32 a) { if (a) glRotateZi(a); }
static void part(const u32* dl) { glCallList(dl); }

static void limb(const u32* a, const u32* b, fx x, fx y, fx len, s32 spread, s32 ang, s32 bend) {
    glPushMatrix(); glTranslatef32(x, y, 0); rz(spread); rx(ang); part(a);
    glTranslatef32(0, -len, 0); rx(bend); part(b); glPopMatrix(1);
}

void drawHero(const Player& p, const Game* g, Vec at) {
    s32 t[J_COUNT] = {}; fx sp = length(p.vel), hs = lengthXZ(p.vel); u32 tk = p.tick;
    int ease = 4; t[J_SPREAD_L] = D(-10); t[J_SPREAD_R] = D(10); t[J_LEGSPREAD] = D(4);
    s32 capeAng = D(8) + (s32)(((s64)hs * D(3.4)) >> 12), flutter = fsin(tk * 700) >> 3;
    Vec fw = yawDir(p.yaw), side = {fw.z, 0, -fw.x};                 // side is the model's +X (Alfred's left)
    bool attack = g && g->attackFrames > 0;
    idleTime = p.state == ST_GROUND && hs < F(.6) && !p.charging ? idleTime + 1 : 0;
    switch (p.state) {
        case ST_GROUND:
            if (p.stagger) { t[J_CROUCH] = F(.32); t[J_LEG_L] = D(-80); t[J_KNEE_L] = D(120); t[J_LEG_R] = D(20); t[J_KNEE_R] = D(95); t[J_ARM_L] = D(-50); t[J_ARM_R] = D(60); t[J_TORSO] = D(28); ease = 2; }      // superhero landing
            else if (p.charging) { int k = tmin(p.chargeFrames, 48); t[J_CROUCH] = k * F(.36) / 48; t[J_LEG_L] = t[J_LEG_R] = -k * D(75) / 48; t[J_KNEE_L] = t[J_KNEE_R] = k * D(120) / 48; t[J_ARM_L] = t[J_ARM_R] = D(50); t[J_TORSO] = D(18); }
            else if (p.sliding) { t[J_LEAN] = D(-24); t[J_LEG_L] = D(-50); t[J_LEG_R] = D(-14); t[J_KNEE_R] = D(50); t[J_CROUCH] = F(.18); t[J_ARM_L] = D(-70); t[J_ARM_R] = D(50); }
            else if (hs > F(.6)) {
                phase += (s32)(((s64)hs * 210) >> 12) + 160; s32 s = fsin(phase), amp = tmin((s32)((s64)hs * D(5.2) >> 12), (s32)D(58));
                t[J_LEG_L] = mul(s, amp); t[J_LEG_R] = -mul(s, amp); s32 c = fcos(phase);
                t[J_KNEE_L] = D(14) + mul(tmax(c, 0), amp + D(18)); t[J_KNEE_R] = D(14) + mul(tmax(-c, 0), amp + D(18));
                t[J_ARM_L] = -mul(s, amp); t[J_ARM_R] = mul(s, amp); t[J_ELB_L] = t[J_ELB_R] = -D(20) - amp / 2; t[J_TORSO] = amp / 5; t[J_CROUCH] = -(iabs(s) >> 5); ease = 2;
            } else {
                s32 b = fsin(tk * 260); t[J_ARM_L] = D(6) + (b >> 5); t[J_ARM_R] = D(6) + (b >> 5); t[J_HEAD] = b >> 6;
                if (idleTime > 150) {                                // look around, then strike a pose
                    int q = idleTime % 600;
                    if (q < 240) t[J_HEADY] = mul(fsin(q * 270), D(48));
                    else if (q > 330) { t[J_ARM_L] = t[J_ARM_R] = D(-4); t[J_SPREAD_L] = D(-48); t[J_SPREAD_R] = D(48); t[J_ELB_L] = t[J_ELB_R] = D(-8); t[J_HEAD] = D(-14); t[J_LEGSPREAD] = D(16); capeAng = D(38); }
                }
            }
            break;
        case ST_SWING: {
            Vec r = p.pivot[p.nPivots ? p.nPivots - 1 : 0] - p.hand(); fx up = tmax(r.y, F(.5));
            t[J_LEAN] = clampv(fatan2(dot(r, fw), up), (s32)D(-75), (s32)D(75)); t[J_BANK] = clampv(-fatan2(dot(r, side), up), (s32)D(-60), (s32)D(60));
            t[J_ARM_R] = D(-176); t[J_SPREAD_R] = 0; t[J_ARM_L] = D(-26); t[J_SPREAD_L] = D(-34); t[J_ELB_L] = D(-34); ease = 3;
            if (p.vel.y < -F(4)) { t[J_LEG_L] = D(26); t[J_LEG_R] = D(12); t[J_KNEE_L] = D(58); t[J_KNEE_R] = D(38); }      // wind-up: legs trail
            else if (p.vel.y < F(5)) { t[J_LEG_L] = D(-22); t[J_LEG_R] = D(4); t[J_KNEE_L] = D(26); t[J_KNEE_R] = D(8); }   // bottom: stretched out
            else { t[J_LEG_L] = D(-78); t[J_LEG_R] = D(-58); t[J_KNEE_L] = D(34); t[J_KNEE_R] = D(16); t[J_TORSO] = D(-10); }     // ascent: kick through
            break;
        }
        case ST_AIR:
            if (p.diving) { t[J_LEAN] = D(128); t[J_ARM_L] = t[J_ARM_R] = D(-172); t[J_HEAD] = D(-26); t[J_LEG_L] = D(5); t[J_LEG_R] = D(-3); ease = 6; }
            else if (p.floating) { t[J_ARM_L] = t[J_ARM_R] = 0; t[J_SPREAD_L] = D(-92); t[J_SPREAD_R] = D(92); t[J_LEG_L] = D(12); t[J_KNEE_L] = D(30); t[J_LEAN] = D(14); capeAng = D(120); }
            else if (g && g->flop) { t[J_LEAN] = D(88); t[J_SPREAD_L] = D(-115); t[J_SPREAD_R] = D(115); t[J_LEGSPREAD] = D(34); t[J_HEAD] = D(-34); ease = 2; }
            else if (p.vel.y > F(3)) { t[J_ARM_L] = D(-150); t[J_ARM_R] = D(-24); t[J_ELB_R] = D(-70); t[J_LEG_L] = D(-62); t[J_KNEE_L] = D(82); t[J_LEG_R] = D(14); t[J_KNEE_R] = D(18); t[J_LEAN] = D(10); }
            else { s32 w = fsin(tk * 900); t[J_ARM_L] = D(-34) + (w >> 3); t[J_ARM_R] = D(-34) - (w >> 3); t[J_SPREAD_L] = D(-74); t[J_SPREAD_R] = D(74); t[J_LEG_L] = D(-34); t[J_KNEE_L] = D(48); t[J_LEG_R] = D(16); t[J_KNEE_R] = D(28); t[J_LEAN] = hs > F(8) ? D(20) : 0; }
            break;
        case ST_ZIP: { Vec d = p.zipTo - p.hand(); t[J_LEAN] = clampv((s32)D(90) - fatan2(d.y, lengthXZ(d)), 0, (s32)D(110)); t[J_ARM_L] = t[J_ARM_R] = D(-172); t[J_HEAD] = D(-30); t[J_KNEE_L] = D(40); t[J_LEG_L] = D(-22); ease = 2; break; }
        case ST_WALLRUN: case ST_CRAWL: {
            bool run = p.state == ST_WALLRUN; if (sp > F(.5)) phase += run ? 1500 : 760; s32 s = fsin(phase);
            t[J_LEAN] = run ? D(-24) : D(6); t[J_ARM_L] = D(-120) + mul(s, D(38)); t[J_ARM_R] = D(-120) - mul(s, D(38)); t[J_ELB_L] = t[J_ELB_R] = D(-28);
            t[J_LEG_L] = D(-58) - mul(s, D(40)); t[J_LEG_R] = D(-58) + mul(s, D(40)); t[J_KNEE_L] = t[J_KNEE_R] = D(88); t[J_SPREAD_L] = D(-28); t[J_SPREAD_R] = D(28); t[J_LEGSPREAD] = D(run ? 8 : 26); t[J_HEAD] = D(-24); break;
        }
        default: break;
    }
    if (attack) { bool l = g->combo & 1; t[l ? J_ARM_L : J_ARM_R] = D(-96); t[l ? J_ELB_L : J_ELB_R] = 0; t[l ? J_ARM_R : J_ARM_L] = D(30); if (g->combo == 3) { t[J_LEG_R] = D(-96); t[J_LEAN] = D(-26); } ease = 1; }
    if (g && g->silkFrames) { t[J_ARM_R] = D(-90); t[J_ELB_R] = 0; ease = 1; }
    if (g && g->pop.frames > 6 && g->pop.colour == 1 && p.state == ST_GROUND && !attack && !g->flop && hs < F(1) && !p.stagger) { t[J_ARM_L] = t[J_ARM_R] = D(-168); t[J_SPREAD_L] = D(-24); t[J_SPREAD_R] = D(24); t[J_CROUCH] = -(iabs(fsin(tk * 1400)) >> 4); }      // victory
    // The cape streams behind the motion: speed lifts it, falling lifts it further.
    if (p.state == ST_AIR || p.state == ST_ZIP || p.state == ST_SWING) capeAng += (s32)(((s64)tmax(-p.vel.y, 0) * D(3.6)) >> 12);
    t[J_CAPE0] = clampv(capeAng, 0, (s32)D(p.diving ? 60 : 150)); t[J_CAPE1] = clampv(capeAng / 3, 0, (s32)D(30)) + flutter * (sp > F(3) ? 3 : 1);
    for (int i = 0; i < J_COUNT; i++) { s32 d = t[i] - cur[i]; int e = i >= J_CAPE0 && i <= J_CAPE1 ? 5 : ease; cur[i] += iabs(d) < e ? d : d / e; }

    s32 flip = 0, twist = 0;
    if (p.trick) { s32 k = p.trickFrames * TURN / 32; if (p.trick == 1) flip = k; else if (p.trick == 2) twist = k; else { flip = -k; twist = k; } }
    (void)spin;

    glPushMatrix(); glTranslatef32(at.x, at.y, at.z); ry(p.yaw + twist);
    if (p.state == ST_SWING) { glTranslatef32(0, F(1.35), 0); rz(cur[J_BANK]); rx(cur[J_LEAN]); glTranslatef32(0, F(-1.45), 0); }
    else { glTranslatef32(0, F(.75) - cur[J_CROUCH], 0); rx(cur[J_LEAN] + flip); rz(cur[J_BANK]); glTranslatef32(0, F(-.75), 0); }
    glScalef32(F(1.12), F(1.12), F(1.12));
    glTranslatef32(0, F(.66), 0);                                    // hips
    limb(mdl_leg, mdl_shoe, F(.125), F(0), F(.28), cur[J_LEGSPREAD], cur[J_LEG_L], cur[J_KNEE_L]);
    limb(mdl_leg, mdl_shoe, -F(.125), F(0), F(.28), -cur[J_LEGSPREAD], cur[J_LEG_R], cur[J_KNEE_R]);
    rx(cur[J_TORSO]); part(mdl_torso);
    limb(mdl_arm, mdl_glove, F(.27), F(.47), F(.24), -cur[J_SPREAD_L], cur[J_ARM_L], cur[J_ELB_L]);
    limb(mdl_arm, mdl_glove, -F(.27), F(.47), F(.24), -cur[J_SPREAD_R], cur[J_ARM_R], cur[J_ELB_R]);
    glPushMatrix(); glTranslatef32(0, F(.52), -F(.2)); rx(cur[J_CAPE0]); part(mdl_cape0); glTranslatef32(0, -F(.30), 0); rx(cur[J_CAPE1]); part(mdl_cape1); glPopMatrix(1);
    glTranslatef32(0, F(.50), 0); rx(cur[J_HEAD] - (p.state == ST_SWING ? cur[J_LEAN] / 3 : 0)); ry(cur[J_HEADY]); part(mdl_head);
    glPopMatrix(1);
}
