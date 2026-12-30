#include "camera/camera.h"

void Camera::reset(const Player& p) {
    int s = sensitivity ? sensitivity : 3;
    *this = Camera(); sensitivity = s;
    yaw = p.yaw; pitch = DEG(14); dist = shown = T.camDist;
    target = p.pos; target.y += T.camHeight; pos = target;
    Pad none; step(p, none);
}

static inline fx ease(fx from, fx to, int div) { fx d = to - from; return from + (d / div ? d / div : d); }

void Camera::step(const Player& p, const Pad& pad) {
    fx hs = lengthXZ(p.vel), sp = length(p.vel);
    // Manual rotation while L is held; a short tap recentres.
    if (pad.held & PAD_L) {
        lHold++;
        int d = !!(pad.held & PAD_LEFT) - !!(pad.held & PAD_RIGHT);
        if (d) { yaw += d * DEG(0.5) * (sensitivity + 1); manual = 70; lHold = 100; }
        if (pad.held & (PAD_UP | PAD_DOWN)) lHold = 100;
    } else { if ((pad.up & PAD_L) && lHold < 14) { centring = true; manual = 0; } lHold = 0; }
    if (manual) manual--;

    // Follow the direction of travel. The turn rate scales with speed and with how far ahead
    // the motion points, so a swing that reverses does not whip the view around.
    if (centring) {
        s32 d = wrapAngle(p.yaw - yaw); yaw += d / 5;
        if (iabs(d) < DEG(3)) centring = false;
    } else if (!manual && p.state != ST_CRAWL && p.state != ST_WALLRUN && hs > F(2.5)) {
        s32 d = wrapAngle(fatan2(p.vel.x, p.vel.z) - yaw);
        fx back = iabs(d) > DEG(120) ? 0 : iabs(d) > DEG(80) ? F(0.4) : ONE;
        fx k = mul(mul(T.camYawRate, back), tmin(fdiv(hs, F(14)), ONE));
        if (p.state == ST_GROUND) k = k >> 1;
        s32 st = (s32)(((s64)d * k * 273) >> 26);
        yaw += clampv(st, -DEG(2.6), DEG(2.6));
    } else if (!manual && (p.state == ST_CRAWL || p.state == ST_WALLRUN)) {
        yaw += wrapAngle(fatan2(-p.wallN.x, -p.wallN.z) - yaw) / 24;
    }
    yaw = wrapAngle(yaw);

    // Pitch: look down in dives and up a little on fast climbs or walls.
    s32 wp = DEG(13);
    if (p.state != ST_GROUND) wp = clampv(DEG(12) - (s32)(((s64)p.vel.y * DEG(0.62)) >> 12), DEG(-6), DEG(p.diving ? 46 : 32));
    if (p.state == ST_CRAWL || p.state == ST_WALLRUN) wp = DEG(-8);
    pitch += (wp - pitch) / (p.diving ? 12 : 20);

    fx fast = clampv(fdiv(sp - F(10), F(24)), 0, ONE);
    dist = ease(dist, T.camDist + mul(T.camDistFast - T.camDist, fast), 24);

    // The target sits above the head and leads the motion slightly.
    Vec want = p.pos + p.vel * T.camLookAhead; 
    // When a wall squeezes the camera in, aim lower as well so Alfred stays framed instead of sliding off the bottom.
    want.y = p.pos.y + F(1.3) + mul(T.camHeight - F(1.3), tmin(fdiv(shown, tmax(dist, ONE)), ONE)) + clampv(mul(p.vel.y, F(0.04)), -F(1.0), F(0.7));
    target.x = ease(target.x, want.x, 4); target.z = ease(target.z, want.z, 4); target.y = ease(target.y, want.y, 5);
    // Easing lags by a few frames of motion; feed the velocity forward so fast swings stay framed.
    target.x += (fx)(((s64)p.vel.x * 205) >> 14); target.z += (fx)(((s64)p.vel.z * 205) >> 14); target.y += (fx)(((s64)p.vel.y * 218) >> 14);

    Vec b = yawDir(yaw); fx cp = fcos(pitch);
    Vec back = {-mul(b.x, cp), fsin(pitch), -mul(b.z, cp)};

    // The view line starts at the body, which is never inside a wall, and stops short of obstacles.
    Vec body = {p.pos.x, p.pos.y + F(1.3), p.pos.z}; Hit h;
    if (raycast(body, target, &h)) target = lerp(body, target, tmax(h.t - F(0.12), 0));
    fx allow = dist;
    if (raycast(target, target + back * (dist + F(0.6)), &h)) {
        fx d = mul(h.t, dist + F(0.6)); allow = d > F(1.8) ? d - F(0.6) : mul(d, F(0.6));
    }
    shown = allow < shown ? tmax(allow, shown - F(1.2)) : ease(shown, allow, 14);
    if (shown > allow + F(0.5)) shown = allow;
    pos = target + back * shown;
    if (overLand(pos.x, pos.z)) pos.y = tmax(pos.y, F(0.4)); else pos.y = tmax(pos.y, SEA_LEVEL + F(0.5));
}
