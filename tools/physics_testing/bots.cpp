// Plays the traversal like a person would and reports how it holds up.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "camera/camera.h"
#include "missions/items.h"
static double D(fx v) { return v / 4096.0; }
struct Stat { double dist = 0, tSwing = 0, tGround = 0, tWall = 0, spd = 0, alt = 0, top = 0, camSwing = 0; int swings = 0, bumps = 0, wallruns = 0, splash = 0, stuck = 0, best = 0, noanchor = 0, wraps = 0; double low = 0, taut = 0; int hist[12] = {}; };
int main(int argc, char** argv) {
    worldInit(); bool trace = argc > 1 && !strcmp(argv[1], "trace"); int secs = 180, runs = trace ? 1 : 12;
    for (int mode = 0; mode < 2; mode++) {
        Stat s; if (mode) tuningLittleHero(); else tuningStandard();
        for (int run = 0; run < runs; run++) {
            Rng r; r.s = 777 + run * 31; Player p; Vec h = kLandmarks[run % 3 == 0 ? LM_HOUSE : LM_NUGGET]; p.reset(h, run * 5000); Camera c; c.sensitivity = 3; c.reset(p);
            Vec goal = {F(250), 0, F(200)}; Pad pad; int hold = 0, wait = 0; Vec mark = p.pos; s32 lastYaw = c.yaw;
            for (int i = 0; i < secs * 60; i++) {
                if (i % 420 == 0 || lengthXZ(goal - p.pos) < F(25)) goal = {F(70) + r.range(F(310)), 0, F(60) + r.range(F(380))};
                u32 k = PAD_UP; Vec g = goal - p.pos; s32 d = wrapAngle(fatan2(g.x, g.z) - c.yaw);
                if (d > DEG(16)) k |= PAD_LEFT; if (d < -DEG(16)) k |= PAD_RIGHT;
                if (mode) k |= PAD_R;                                   // Little Hero: just hold R
                else if (p.state == ST_SWING) {                         // let go on the way up, roughly like a human
                    Vec q = p.hand() - p.pivot[p.nPivots - 1]; bool up = p.vel.y > F(5) && q.x * (s64)p.vel.x + q.z * (s64)p.vel.z > 0;
                    hold++; bool rel = (up && atan2(D(lengthXZ(q)), -D(q.y)) > (.62 + run % 4 * .1)) || hold > 170; if (!rel) k |= PAD_R; else wait = 8 + r.range(16);
                } else { hold = 0; if (wait > 0) wait--; else if (p.state == ST_AIR ? p.vel.y < F(2) : true) k |= (p.swingBuffer || !(pad.held & PAD_R)) ? PAD_R : 0; }
                pad.down = k & ~pad.held; pad.up = pad.held & ~k; pad.held = k;
                Vec o = p.pos; p.step(pad, c.yaw); c.step(p, pad);
                if (trace && i < 1500 && i % 10 == 0) printf("%d t%5.2f %-7s p %6.1f %5.1f %6.1f v %5.1f vy %5.1f rope %4.1f ten %5.0f cam %4d\n", mode, i / 60., kStateNames[p.state], D(p.pos.x), D(p.pos.y), D(p.pos.z), D(p.speed()), D(p.vel.y), D(p.rope), D(p.tension), c.yaw * 360 / 32768);
                s.dist += D(lengthXZ(p.pos - o)); s.spd += D(p.speed()); s.alt += D(p.pos.y); s.top = fmax(s.top, D(p.speed()));
                s.tSwing += p.state == ST_SWING; s.low += p.state == ST_SWING && p.pos.y < F(2.5); s.taut += p.tension > 0; s.tGround += p.state == ST_GROUND; s.tWall += p.state == ST_WALLRUN;
                s.bumps += !!(p.events & EV_BUMP); s.wallruns += !!(p.events & EV_WALLRUN); s.splash += !!(p.events & EV_SPLASH); s.noanchor += !!(p.events & EV_NOANCHOR); s.wraps += !!(p.events & EV_WRAP);
                s.camSwing = fmax(s.camSwing, fabs(wrapAngle(c.yaw - lastYaw) * 360. / 32768)); lastYaw = c.yaw;
                if (i % 300 == 299) { if (lengthXZ(p.pos - mark) < F(6)) { s.stuck++; if (!trace) printf("   stuck near %.0f %.0f %.0f %s run %d t %d goal %.0f %.0f\n", D(p.pos.x), D(p.pos.y), D(p.pos.z), kStateNames[p.state], run, i / 60, D(goal.x), D(goal.z)); } mark = p.pos; }
            }
            s.swings += p.swings; if (p.bestChain > s.best) s.best = p.bestChain;
        }
        printf("  taut %.0f%% of swing time, below 2.5 m for %.0f%% of it\n", 100 * s.taut / s.tSwing, 100 * s.low / s.tSwing);
        double n = secs * 60. * runs;
        printf("%s: avg speed %.1f m/s (top %.1f), avg height %.1f m, swinging %.0f%% ground %.0f%% wall %.0f%%, per minute: %.1f swings %.1f bumps %.1f wall runs %.1f wraps %.1f missed anchors %.2f splashes; best chain %d, stuck windows %d of %.0f, max camera turn %.1f deg/frame\n",
               mode ? "LITTLE HERO" : "STANDARD", s.spd / n, s.top, s.alt / n, 100 * s.tSwing / n, 100 * s.tGround / n, 100 * s.tWall / n, s.swings * 3600 / n, s.bumps * 3600 / n, s.wallruns * 3600 / n, s.wraps * 3600 / n, s.noanchor * 3600 / n, s.splash * 3600 / n, s.best, s.stuck, n / 300, s.camSwing);
    }
}
