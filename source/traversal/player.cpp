#include "traversal/player.h"

const char* const kStateNames[ST_COUNT] = {"GROUND", "AIR", "SWING", "WALLRUN", "CRAWL", "ZIP"};

static inline fx dt(fx v) { return (fx)(((s64)v * 273 + 8192) >> 14); }        // v / 60, rounded
static inline Vec dt(Vec v) { return {dt(v.x), dt(v.y), dt(v.z)}; }
static inline Vec flat(Vec v) { return {v.x, 0, v.z}; }

void Player::reset(Vec p, s32 y) {
    *this = Player();
    pos = safePos = p; yaw = safeYaw = y;
    state = ST_AIR; anchor = prevAnchor = candidate = -1;
    energy = F(100); trickMult = 1;
}

void Player::respawn() {
    pos = safePos; pos.y += F(1.2); vel = {0, 0, 0}; yaw = safeYaw;
    nPivots = 0; anchor = -1; chain = 0; diving = floating = charging = false; stagger = 0;
    setState(ST_AIR);
}

void Player::setState(State s) { state = s; stateFrames = 0; if (s != ST_AIR) { diving = floating = false; } if (s != ST_GROUND) charging = sliding = false; }

// ---------------------------------------------------------------- collision

// Moves one axis at a time and clamps to the first face met. Steps are at most
// maxSpeed/60 = 0.87 m, and every collider is at least 1 m thick, so nothing tunnels.
bool Player::move(Vec d) {
    hitWall = false; hitTop = 0;
    constexpr fx M = F(1.0);
    Vec lo = {pos.x - HALF_W - M, pos.y - M, pos.z - HALF_W - M};
    Vec hi = {pos.x + HALF_W + M, pos.y + BODY_H + M, pos.z + HALF_W + M};
    const Box* b[24]; int n = gatherBoxes(lo, hi, b, 24);
    constexpr fx E = 4;
    for (int axis = 0; axis < 2; axis++) {
        fx& p = axis ? pos.z : pos.x; fx dd = axis ? d.z : d.x;
        if (!dd) continue;
        p += dd;
        for (int i = 0; i < n; i++) {
            const Box& q = *b[i];
            if (pos.x + HALF_W <= q.x0 || pos.x - HALF_W >= q.x1 || pos.z + HALF_W <= q.z0 || pos.z - HALF_W >= q.z1) continue;
            if (pos.y + BODY_H <= q.y0 || pos.y >= q.y1) continue;
            if (q.y1 - pos.y <= F(0.55) && grounded) { pos.y = q.y1; continue; }     // small step
            fx f0 = axis ? q.z0 : q.x0, f1 = axis ? q.z1 : q.x1;
            p = dd > 0 ? f0 - HALF_W - E : f1 + HALF_W + E;
            hitWall = true; hitTop = q.y1;
            hitN = {0, 0, 0}; (axis ? hitN.z : hitN.x) = dd > 0 ? -ONE : ONE;
        }
    }
    pos.y += d.y;
    bool was = grounded; grounded = false;
    for (int i = 0; i < n; i++) {
        const Box& q = *b[i];
        if (pos.x + HALF_W <= q.x0 || pos.x - HALF_W >= q.x1 || pos.z + HALF_W <= q.z0 || pos.z - HALF_W >= q.z1) continue;
        if (pos.y + BODY_H <= q.y0 || pos.y >= q.y1) {
            if (was && d.y <= 0 && pos.y >= q.y1 && pos.y - q.y1 < F(0.35)) { pos.y = q.y1; grounded = true; }
            continue;
        }
        if (d.y <= 0) { pos.y = q.y1; grounded = true; }
        else { pos.y = q.y0 - BODY_H - E; if (vel.y > 0) vel.y = 0; }
    }
    if (d.y <= 0 && pos.y <= 0 && pos.y > F(-1.5) && overLand(pos.x, pos.z)) { pos.y = 0; grounded = true; }
    return hitWall;
}

// Safety net: if the body ever starts inside a box, lift it onto the roof.
void Player::unembed() {
    const Box* b[8];
    int n = gatherBoxes({pos.x - HALF_W + 64, pos.y + 64, pos.z - HALF_W + 64}, {pos.x + HALF_W - 64, pos.y + BODY_H - 64, pos.z + HALF_W - 64}, b, 8);
    for (int i = 0; i < n; i++) pos.y = tmax(pos.y, b[i]->y1);
}

bool Player::nearWall(Vec dir, Vec* nOut) {
    Vec from = {pos.x, pos.y + F(0.8), pos.z}; Hit h;
    if (!raycast(from, from + dir * F(1.1), &h) || h.normal.y) return false;
    *nOut = h.normal; return true;
}

// ---------------------------------------------------------------- shared movement

// Turns horizontal velocity towards the wish direction without changing its size,
// so steering never adds energy. Below walking pace it accelerates instead.
void Player::steer(Vec wish, fx turnDeg, fx accelRate) {
    if (!wish.x && !wish.z) return;
    fx sp = lengthXZ(vel);
    fx along = dot(flat(vel), wish);
    if (sp < F(4) || along < -(sp >> 1)) {          // slow, or asking to turn back: push
        vel = vel + dt(wish * (sp < F(4) ? accelRate : accelRate + F(8)));
        return;
    }
    s32 cur = fatan2(vel.x, vel.z), want = fatan2(wish.x, wish.z);
    s32 diff = wrapAngle(want - cur), mx = (s32)(((s64)turnDeg * 6213) >> 24);     // deg/s to units per step
    diff = clampv(diff, -mx, mx);
    s32 a = cur + diff;
    vel.x = mul(sp, fsin(a)); vel.z = mul(sp, fcos(a));
    if (sp < F(16)) vel = vel + dt(wish * accelRate);
}

void Player::limitSpeed() {
    fx sp = length(vel);
    if (sp > T.softSpeed) {
        fx ex = sp - T.softSpeed;
        fx ns = tmin(sp - dt(mul(ex, T.softDrag)), T.maxSpeed);
        vel = scaled(vel, ns, sp);
    }
    if (sp > topSpeed) topSpeed = tmin(sp, T.maxSpeed);
}

// ---------------------------------------------------------------- silk

bool Player::tryAttach(Vec wish, Vec camF) {
    bool steering = wish.x || wish.z;
    AnchorQuery q = {hand(), vel, wish, camF, prevAnchor, candidate, steering, false};
    int a = selectAnchor(q);
    if (a < 0) return false;
    Vec ap = anchorPos(gWorld.anchors[a]), h = hand();
    fx d = length(ap - h);
    bool fromGround = grounded;
    anchor = a; pivot[0] = ap; nPivots = 1; rope = d;
    // Reel in so that the bottom of the arc clears whatever is underneath.
    Vec mid = {(pos.x + ap.x) >> 1, 0, (pos.z + ap.z) >> 1};
    fx fl = tmax(floorBelow(pos.x, pos.z, pos.y + F(0.5)), floorBelow(mid.x, mid.z, pos.y + F(0.5)));
    ropeWanted = clampv(ap.y - fl - HAND_H - T.clearance, T.minRope, d);
    if (fromGround) { vel.y = tmax(vel.y, T.groundLaunch); vel = vel + (steering ? wish : camF) * F(4); }
    grounded = false; chain++; swings++;
    if (chain > bestChain) bestChain = chain;
    setState(ST_SWING); swingBuffer = 0; trick = 0;
    events |= EV_ATTACH;
    return true;
}

void Player::release(bool jump) {
    // World-space velocity carries straight over; the assists only ever add a little.
    if (vel.y > 0) {
        vel.y += T.releaseUp;
        fx sp = lengthXZ(vel);
        if (sp > F(2)) vel = vel + scaled(flat(vel), T.releaseFwd, sp);
    }
    if (jump) { vel.y = tmax(vel.y, 0) + T.releaseJump; events |= EV_JUMP; }
    prevAnchor = anchor; anchor = -1; nPivots = 0; tension = 0;
    energy = tmin(energy + F(4), F(100));
    events |= EV_RELEASE;
    setState(ST_AIR);
}

// The silk bends around building corners: when something blocks the last span, a temporary
// pivot goes on the nearest edge. If no clean pivot exists, let go with momentum intact.
void Player::updateWrap() {
    Vec h = hand();
    if (nPivots > 1 && !raycast(h, pivot[nPivots - 2], nullptr)) {
        fx seg = length(pivot[nPivots - 1] - pivot[nPivots - 2]);
        nPivots--; rope += seg; ropeWanted += seg;
        return;
    }
    Vec pv = pivot[nPivots - 1]; Hit hit;
    if (!raycast(h, pv, &hit)) return;
    if (nPivots == MAX_PIVOTS) { release(false); return; }
    const Box& q = gWorld.boxes[hit.box];
    constexpr fx O = F(0.12);
    Vec cand[8]; int nc = 0;
    Vec at = lerp(h, pv, hit.t);
    for (int i = 0; i < 4; i++) cand[nc++] = {(i & 1) ? q.x1 + O : q.x0 - O, at.y, (i & 2) ? q.z1 + O : q.z0 - O};
    cand[nc++] = {at.x, q.y1 + O, q.z0 - O}; cand[nc++] = {at.x, q.y1 + O, q.z1 + O};
    cand[nc++] = {q.x0 - O, q.y1 + O, at.z}; cand[nc++] = {q.x1 + O, q.y1 + O, at.z};
    int best = -1; fx bestExtra = F(3);                  // only accept pivots close to the straight line
    fx straight = length(pv - h);
    for (int i = 0; i < nc; i++) {
        fx extra = length(cand[i] - h) + length(pv - cand[i]) - straight;
        if (extra < bestExtra && !raycast(h, cand[i], nullptr) && !raycast(cand[i], pv, nullptr)) { best = i; bestExtra = extra; }
    }
    if (best < 0) { release(false); return; }
    fx seg = length(pv - cand[best]);
    pivot[nPivots++] = cand[best];
    rope = tmax(rope - seg, tmax(T.minRope >> 1, length(cand[best] - h)));
    ropeWanted = tmin(rope, tmax(ropeWanted - seg, T.minRope));
    events |= EV_WRAP;
}

void Player::stepSwing(const Pad& pad, Vec wish) {
    Vec before = vel;
    bool lm = pad.held & PAD_L;
    fx sp = length(vel), hs = lengthXZ(vel);
    Vec head = hs > F(2) ? scaled(flat(vel), ONE, hs) : (wish.x || wish.z) ? wish : yawDir(yaw);
    Vec p = pivot[nPivots - 1];
    Vec r = normalized(hand() - p);                       // from the pivot towards the player

    steer(wish, T.swingTurn, F(6));
    vel.y -= dt(mul(T.gravity, T.swingGravity));

    // Pumping: push along the arc, mostly on the way down, fading out with speed.
    bool wantsFwd = T.littleHero || dot(wish, head) > F(0.3);
    if (wantsFwd && sp < T.pumpMaxSpeed) {
        Vec tan = head - r * dot(head, r);
        fx k = mul(T.pump, ONE - fdiv(sp, T.pumpMaxSpeed));
        if (vel.y > F(2)) k = k / 3;
        vel = vel + dt(tan * k);
    }
    // Skimming the street on a rope that is still too long: the silk hauls the player up.
    if (rope > ropeWanted && vel.y < F(3) && pos.y - floorBelow(pos.x, pos.z, pos.y + F(0.5)) < F(3.5)) vel = vel - dt(r * T.lowPull);
    limitSpeed();

    if (lm && (pad.held & PAD_UP)) { rope = tmax(rope - dt(T.reelSpeed), T.minRope); ropeWanted = tmin(ropeWanted, rope); }
    else if (rope > ropeWanted) {
        // Slack is gathered at once (it costs nothing); under tension the silk reels in steadily.
        rope = tmin(rope, length(hand() - p) + F(0.05));
        rope = tmax(rope - dt(T.reelSpeed), ropeWanted);
    }

    // Unilateral distance constraint: slack inside the radius, inelastic at the limit.
    Vec next = hand() + dt(vel);
    Vec d = next - p; fx dist = length(d);
    tension = 0;
    if (dist > rope) {
        Vec n = scaled(d, ONE, dist);
        fx vr = dot(vel, n);
        if (vr > 0) {
            fx s0 = length(vel);
            vel = vel - n * vr;
            fx s1 = length(vel);
            tension = vr * 60;
            if (s1 > F(1)) {
                // In steady motion this undoes the tiny loss from stepping along chords. At a hard
                // catch only a share of the lost speed is turned along the arc.
                fx keep = vr < (s0 >> 4) ? (s0 + s1) >> 1 : s1 + mul(s0 - s1, T.redirect);
                vel = scaled(vel, keep, s1);
            }
        }
        next = p + n * rope;
    }
    // Arcade assist: cancel most of the sideways pull of an off-centre anchor, so street swings
    // stay in the street. Only acts sideways, so it never adds forward energy.
    if (!(pad.held & (PAD_LEFT | PAD_RIGHT)) || lm || T.littleHero) {
        Vec side = {head.z, 0, -head.x};
        fx dv = dot(vel - before, side);
        vel = vel - side * mul(dv, T.lateralAssist);
    }
    Vec from = pos;
    bool wall = move(next - hand());
    swingDist += length(pos - from);

    if (grounded) { if (vel.y <= 0 && stateFrames > 6) { release(false); land(); return; } grounded = false; }
    if (wall) {
        fx into = -dot(vel, hitN);
        if (into > 0) {
            if (hitTop - pos.y < F(1.8) && hitTop > pos.y) {              // skim over the parapet
                release(false); vel.y = tmax(vel.y, F(8)); events |= EV_VAULT; return;
            }
            vel = vel + hitN * into;
            if (into > T.wallRunMin) {
                bool toward = dot(wish, hitN) < F(-0.3) || T.littleHero;
                release(false);
                if (toward) {
                    wallN = hitN; vel.y = tmax(vel.y, clampv(mul(into, F(0.8)), F(9), F(18)));
                    setState(ST_WALLRUN); events |= EV_WALLRUN;
                } else { vel = vel + hitN * F(5); vel.y = tmax(vel.y, F(3)); events |= EV_BUMP; }
                return;
            }
        }
    }
    if (pos.y < SEA_LEVEL) { events |= EV_SPLASH; return; }
    updateWrap();
    if (state != ST_SWING) return;

    if (pad.down & PAD_A) { release(true); return; }
    if (!(pad.held & PAD_R)) { release(false); return; }
    if (T.littleHero) {
        // Holding R does everything: let go near the top of the upswing, then catch the next one.
        Vec h = hand(), pp = pivot[nPivots - 1];
        fx past = dot(flat(h - pp), head);
        if (stateFrames > 20 && vel.y > F(3) && past > mul(rope, F(0.55))) { release(false); reattach = 14; }
        else if (stateFrames > 60 && vel.y < F(1) && past > mul(rope, F(0.25))) { release(false); reattach = 4; }
        else if (stateFrames > 200) { release(true); reattach = 10; }
    }
}

// ---------------------------------------------------------------- ground and air

void Player::land() {
    landSpeed = iabs(tmin(lastVel.y, 0));
    events |= EV_LAND; chain = 0; trick = 0; trickMult = 1; coyote = T.coyoteFrames;
    fx hs = lengthXZ(vel);
    setState(ST_GROUND);
    if (landSpeed > F(30)) { events |= EV_HEAVY; stagger = T.littleHero ? 8 : 18; }
    sliding = hs > T.runSpeed + F(3);
    vel.y = 0; grounded = true;
}

void Player::stepGround(const Pad& pad, Vec wish) {
    fx sp = lengthXZ(vel);
    if (stagger) { stagger--; wish = {0, 0, 0}; }
    if (sp > T.runSpeed + F(1)) {                          // momentum slide: ease down, keep steering
        steer(wish, F(140), 0);
        fx ns = tmax(sp - dt(wish.x || wish.z ? F(9) : F(22)), T.runSpeed);
        vel = scaled(vel, ns, sp);
    } else {
        sliding = false;
        Vec want = charging ? Vec{0, 0, 0} : wish * T.runSpeed, d = want - flat(vel);
        fx dl = length(d), st = dt(T.runAccel);
        vel = dl <= st ? want : flat(vel) + scaled(d, st, dl);
    }
    vel.y = -F(1);

    fx jump = 0;
    if (pad.down & PAD_A) {
        if (sp > F(3)) jump = T.jumpVel;                   // moving: respond at once
        else { charging = true; chargeFrames = 0; }
    }
    if (charging) {
        chargeFrames++;
        if (!(pad.held & PAD_A)) {
            fx k = clampv((chargeFrames - 12) * ONE / 36, 0, (int)ONE);
            jump = T.jumpVel + mul(T.moonJumpVel - T.jumpVel, k);
            if (k > ONE / 4) events |= EV_MOONJUMP;
            charging = false;
        }
    }
    if (jump) {
        vel.y = jump; grounded = false; events |= EV_JUMP; coyote = 0;
        setState(ST_AIR); move(dt(vel)); return;
    }
    if (move(dt(vel)) && dot(vel, hitN) < 0) {
        fx rise = hitTop - pos.y;
        if (rise > 0 && rise < F(1.7)) {                   // vault low obstacles
            vel.y = F(5) + mul(rise, F(4)); grounded = false; events |= EV_VAULT; setState(ST_AIR); return;
        }
        fx into = -dot(vel, hitN);
        vel = vel + hitN * into;
        if (into > F(9) && dot(wish, hitN) < F(-0.5)) {    // run straight up the wall
            wallN = hitN; vel.y = F(13); grounded = false; setState(ST_WALLRUN); events |= EV_WALLRUN; return;
        }
    }
    if (!grounded) { setState(ST_AIR); vel.y = 0; coyote = T.coyoteFrames; }
    else if (++safeFrames > 20) { safePos = pos; safeYaw = yaw; safeFrames = 0; }
}

void Player::stepAir(const Pad& pad, Vec wish, Vec camF) {
    bool lm = pad.held & PAD_L;
    diving = lm && (pad.held & PAD_DOWN);
    if (coyote > 0) {
        coyote--;
        if (pad.down & PAD_A) { vel.y = T.jumpVel; events |= EV_JUMP; coyote = 0; aHold = 0; trick = 0; return; }
    }
    if ((pad.down & PAD_A) && !trick) {
        trick = 1 + (swings + tick) % 3; trickFrames = 0; events |= EV_TRICK;
        trickMult = tmin(trickMult + 1, 9);
        energy = tmin(energy + F(6), F(100));
    }
    if (trick && ++trickFrames > 32) trick = 0;
    aHold = (pad.held & PAD_A) ? aHold + 1 : 0;
    bool wasF = floating;
    floating = aHold > 16 && vel.y < 0 && energy > 0 && !diving;
    if (floating) { energy = tmax(energy - dt(F(22)), 0); if (!wasF) events |= EV_FLOAT; }

    steer(wish, T.airTurn, T.airAccel);
    fx g = T.gravity;
    if (diving) g = mul(g, T.diveGravity);
    else if (floating) { g = mul(g, T.floatGravity); if (vel.y < -F(5)) vel.y += dt(F(30)); }
    vel.y -= dt(g);
    if (diving) {                                          // tip some of the fall into forward speed
        fx hs = lengthXZ(vel);
        Vec f = hs > F(1) ? scaled(flat(vel), ONE, hs) : yawDir(yaw);
        vel = vel + dt(f * F(7));
    }
    limitSpeed();
    lastVel = vel;                                         // remembered for landing strength
    if (move(dt(vel)) && dot(vel, hitN) < 0) {
        fx into = -dot(vel, hitN), rise = hitTop - pos.y;
        if (rise > 0 && rise < F(1.9) && vel.y > -F(16)) { // catch the ledge
            vel.y = tmax(vel.y, F(6) + mul(rise, F(3))); events |= EV_VAULT; return;
        }
        vel = vel + hitN * into;
        bool toward = dot(wish, hitN) < F(-0.3) || (T.littleHero && (pad.held & PAD_R));
        if (toward && into > T.wallRunMin && !diving) {
            wallN = hitN; vel.y = tmax(vel.y, clampv(mul(into, F(0.8)), F(9), F(18)));
            setState(ST_WALLRUN); events |= EV_WALLRUN; return;
        }
        if (into > F(10)) { vel = vel + hitN * F(4); events |= EV_BUMP; }
    }
    if (grounded) { land(); return; }
    if (pos.y < SEA_LEVEL) { events |= EV_SPLASH; return; }
    Vec n;
    if ((pad.held & PAD_Y) && nearWall(camF, &n)) {
        wallN = n; vel = {0, 0, 0}; setState(ST_CRAWL); events |= EV_CRAWL; return;
    }
    if (reattach) reattach--;
    if ((T.littleHero ? (pad.held & PAD_R) && !reattach : swingBuffer > 0) && (T.littleHero ? (stateFrames & 3) == 0 : true)) {
        if (!tryAttach(wish, camF)) { if (swingBuffer == 1) events |= EV_NOANCHOR; }
    }
}

// ---------------------------------------------------------------- walls

void Player::stepWallRun(const Pad& pad, Vec wish) {
    vel.y -= dt(T.gravity >> 1);
    vel = vel - wallN * dot(vel, wallN) - wallN * F(2);    // stay pressed against the wall
    if (pad.down & PAD_A) {
        vel = vel + wallN * F(13); vel.y = F(12); events |= EV_JUMP; setState(ST_AIR); return;
    }
    Vec want = dt(vel);
    bool touching = move(want);
    if (!touching) {                                       // reached the roof edge (or a corner)
        vel = vel - wallN * F(6); vel.y = tmax(tmin(vel.y, F(9)), F(6)); events |= EV_VAULT; setState(ST_AIR); return;
    }
    if (grounded) { land(); return; }
    if ((pad.held & PAD_Y)) { vel = {0, 0, 0}; setState(ST_CRAWL); events |= EV_CRAWL; return; }
    if (T.littleHero && (pad.held & PAD_R)) { vel.y = tmax(vel.y, F(8)); }     // keep climbing to the top
    else if (vel.y < F(1) || dot(wish, wallN) > F(0.5)) { vel = vel + wallN * F(6); setState(ST_AIR); return; }
    if (swingBuffer > 0 && !T.littleHero) {
        Vec f = flat(vel); fx l = length(f);
        tryAttach(l > F(3) ? scaled(f, ONE, l) : wallN, wallN);
    }
}

void Player::stepCrawl(const Pad& pad, Vec wish, Vec camF) {
    (void)wish; (void)camF;
    if (pad.down & PAD_A) { vel = wallN * F(12); vel.y = F(12); events |= EV_JUMP; setState(ST_AIR); return; }
    if (!(pad.held & PAD_Y)) { vel = wallN * F(1); setState(ST_AIR); return; }
    fx up = (pad.held & PAD_UP) ? ONE : (pad.held & PAD_DOWN) ? -ONE : 0;
    fx sd = (pad.held & PAD_RIGHT) ? ONE : (pad.held & PAD_LEFT) ? -ONE : 0;
    Vec right = {wallN.z, 0, -wallN.x};                    // to the right when facing the wall
    vel = right * mul(sd, T.crawlSpeed); vel.y = mul(up, T.crawlSpeed);
    if (!move(dt(vel - wallN * F(3)))) {
        if (up > 0) { vel = wallN * -F(6); vel.y = F(8); events |= EV_VAULT; }
        setState(ST_AIR); return;
    }
    if (grounded && up < 0) land(); else grounded = false;
}

void Player::stepZip(const Pad& pad) {
    (void)pad;
    Vec d = zipTo - hand(); fx l = length(d);
    if (l < F(2.4) || stateFrames > 90) {
        fx hs = lengthXZ(d);
        Vec f = hs > F(0.5) ? scaled(flat(d), ONE, hs) : yawDir(yaw);
        vel = f * F(15); vel.y = F(11); setState(ST_AIR); return;
    }
    Vec want = scaled(d, T.zipSpeed, l), dv = want - vel; fx a = length(dv), st = dt(F(170));
    vel = a <= st ? want : vel + scaled(dv, st, a);
    if (move(dt(vel)) || grounded) {
        grounded = false;
        if (stateFrames > 5) { vel = {0, F(12), 0}; vel = vel - hitN * (hitWall ? F(3) : 0); setState(ST_AIR); events |= EV_VAULT; }
    }
}

// ---------------------------------------------------------------- step

void Player::step(const Pad& pad, s32 camYaw) {
    events = 0; tick++; stateFrames++;
    Vec camF = yawDir(camYaw), camR = yawRight(camYaw);
    int ix = !!(pad.held & PAD_RIGHT) - !!(pad.held & PAD_LEFT), iy = !!(pad.held & PAD_UP) - !!(pad.held & PAD_DOWN);
    if (pad.held & PAD_L) ix = iy = 0;                     // L turns the D-pad into a modifier
    if (T.littleHero && T.autoForward && !iy) iy = 1;
    Vec wish = {camF.x * iy + camR.x * ix, 0, camF.z * iy + camR.z * ix};
    if (ix && iy) wish = wish * F(0.70711);

    if (pad.down & PAD_R) swingBuffer = T.bufferFrames;
    else if (!(pad.held & PAD_R)) swingBuffer = 0;
    else if (swingBuffer > 0) swingBuffer--;

    unembed();
    if ((pad.down & PAD_X) && state != ST_ZIP) {
        AnchorQuery q = {hand(), vel, camF, camF, -1, -1, true, true};
        int a = energy >= F(15) ? selectAnchor(q) : -1;
        if (a >= 0) {
            if (state == ST_SWING) release(false);
            zipTo = anchorPos(gWorld.anchors[a]); energy -= F(15); grounded = false;
            vel.y = tmax(vel.y, F(4)); setState(ST_ZIP); events |= EV_ZIP;
        } else events |= energy < F(15) ? EV_NOENERGY : EV_NOANCHOR;
    }
    if (state == ST_GROUND && (T.littleHero ? (pad.held & PAD_R) && !(tick & 7) : swingBuffer > 0) && !stagger)
        if (!tryAttach(wish, camF) && (T.littleHero || swingBuffer == 1)) {
            if (T.littleHero) { vel.y = T.moonJumpVel; grounded = false; setState(ST_AIR); events |= EV_JUMP; }
            else events |= EV_NOANCHOR;
        }

    if (state != ST_AIR) airFrames = 0; else airFrames++;
    switch (state) {
        case ST_GROUND: stepGround(pad, wish); break;
        case ST_AIR: stepAir(pad, wish, camF); break;
        case ST_SWING: stepSwing(pad, wish); break;
        case ST_WALLRUN: stepWallRun(pad, wish); break;
        case ST_CRAWL: stepCrawl(pad, wish, camF); break;
        case ST_ZIP: stepZip(pad); break;
        default: break;
    }
    if (state != ST_SWING && nPivots) { nPivots = 0; anchor = -1; }
    if (state != ST_AIR) lastVel = vel;
    energy = tmin(energy + dt(F(state == ST_GROUND ? 8 : 3)), F(100));
    if (events & EV_SPLASH) { respawn(); events |= EV_SPLASH; }

    // Facing follows motion, or the wall.
    s32 want = yaw;
    if (state == ST_CRAWL || state == ST_WALLRUN) want = fatan2(-wallN.x, -wallN.z);
    else if (lengthXZ(vel) > F(1)) want = fatan2(vel.x, vel.z);
    yaw += wrapAngle(want - yaw) / (state == ST_GROUND ? 4 : 6);
    yaw = wrapAngle(yaw);

    if (state == ST_AIR || state == ST_GROUND) {
        if ((tick & 7) == 0) {
            AnchorQuery q = {hand(), vel, wish, camF, prevAnchor, candidate, wish.x || wish.z, false};
            candidate = selectAnchor(q);
        }
    } else candidate = -1;
}
