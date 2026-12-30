#include "missions/game.h"
extern const Mission kIncidents[]; extern const bool kIncidentOnRoof[]; extern const int kIncidentCount;
static inline fx dt(fx v) { return (fx)(((s64)v * 273 + 8192) >> 14); }
static inline Vec dt(Vec v) { return {dt(v.x), dt(v.y), dt(v.z)}; }
static inline bool near(Vec a, Vec b, fx r) { Vec d = a - b; return iabs(d.x) < r && iabs(d.y) < r && iabs(d.z) < r && length(d) < r; }
static inline Vec body(const Player& p) { return {p.pos.x, p.pos.y + F(0.8), p.pos.z}; }

void Game::begin(const SaveData& s) {
    *this = Game(); save = s; rng.s = 0x1234567 ^ (s.sequence * 7919 + 1); race = -1; raceLast = -1; health = 5; landedAt = -1; incidentCooldown = 60 * 12;
    applySettings();
    Vec h = kLandmarks[LM_HOUSE]; p.reset({h.x, h.y + F(0.5), h.z}, TURN / 2);
    cam.sensitivity = save.camSens; cam.reset(p); lastPos = p.pos;
    for (int i = 0; i < kItemCount; i++) if (taken(i)) counts[kItems[i].kind]++;
    if (save.storyStep < kMissionCount) startMission(&kMissions[save.storyStep], true);
}
void Game::applySettings() { T.autoForward = save.autoForward; if (save.littleHero) tuningLittleHero(); else tuningStandard(); cam.sensitivity = save.camSens; }
int Game::totalItems(int kind) const { int n = 0; for (int i = 0; i < kItemCount; i++) n += kItems[i].kind == kind; return n; }

void Game::say(Speaker who, const char* text) {
    int n = 0; while (text[n]) n++;
    if (nTalk == 4) { for (int i = 1; i < 4; i++) talk[i - 1] = talk[i]; nTalk = 3; }
    talk[nTalk++] = {who, text, 100 + n * 4}; if (nTalk == 1) events |= GE_TALK;
}
void Game::skipTalk() { if (nTalk) talk[0].frames = 1; }
void Game::popup(const char* t, int colour) { pop = {t, 46, (u8)colour}; }

// ---------------------------------------------------------------- missions

Vec Game::placePos(int pl) const {
    if (pl == 99) return kRoofs[kTutorialRoof].p;
    if (pl >= 200) return kStreets[(pl - 200) % kStreetCount];
    if (pl >= 100) return kRoofs[(pl - 100) % kRoofCount].p;
    if (pl >= 0) return kLandmarks[pl];
    return offerAt;
}
void Game::startMission(const Mission* m, bool isStory) { mission = m; story = isStory; stepNo = 0; carrying = propVisible = false; offer = nullptr; enterStep(); }

void Game::enterStep() {
    const MissionStep& s = mission->steps[stepNo];
    stepFrames = stepCount = 0; hasTarget = propVisible = false; timeLeft = s.seconds * (T.littleHero ? 0 : 60);      // Little Hero has no timers
    moved = 0; lookFrom = cam.yaw; landedAt = -1; targetRadius = F(3);
    if (s.say) { nTalk = 0; say(s.who, s.say); }          // a quick player never sees last step's advice
    if (s.place >= 0 || s.place == -2) { target = placePos(s.place); hasTarget = true; }
    if (s.place == -3) {                                   // some other roof, a decent swing away
        int best = 0; fx bd = 0;
        for (int k = 0; k < 6; k++) { int i = rng.range(kRoofCount); fx d = length(kRoofs[i].p - p.pos); if (d < F(220) && d > bd) { bd = d; best = i; } }
        target = kRoofs[best].p; hasTarget = true;
    }
    switch (s.type) {
        case S_GOTO: targetRadius = F(s.n); break;
        case S_CAT: propVisible = true; carrying = false; prop = target; propKind = S_CAT; propYaw = 0; break;
        case S_DELIVER: carrying = true; propVisible = propKind == S_CAT; targetRadius = F(5); break;
        case S_BALLOON: propVisible = true; carrying = false; propKind = S_BALLOON; prop = target; prop.y += F(9); break;
        case S_TROLLEY: propVisible = true; carrying = false; propKind = S_TROLLEY; prop = target; propYaw = 0; propVel = {0, 0, F(9)}; break;
        case S_FIGHT: spawnFoes(s.n, target, false); break;
        case S_PIGEONS: spawnFoes(s.n, target, true); break;
        case S_NUGGET: targetRadius = F(2.5); break;
        case S_END: finishMission(true); break;
        default: break;
    }
}
void Game::advance() { events |= GE_STEP; stepNo++; enterStep(); }

void Game::finishMission(bool ok) {
    if (!mission) return;
    if (ok) {
        events |= GE_MISSION | GE_SAVE; popup(story ? "ISSUE COMPLETE!" : "GOOD DEED!", 1);
        if (story) { if (save.storyStep < kMissionCount) save.storyStep++; } else save.incidents++;
    } else { events |= GE_FAIL; popup("WHOOPS!", 2); say(SP_ELLA, "Never mind! Even heroes drop things. Try another one."); }
    mission = nullptr; hasTarget = propVisible = carrying = false; timeLeft = 0; propKind = 0;
    for (Foe& f : foes) if (f.state != FOE_WRAPPED) f.state = FOE_NONE;
    incidentCooldown = 60 * 9;
}

int Game::foesLeft() const { int n = 0; for (const Foe& f : foes) n += f.state != FOE_NONE && f.state != FOE_WRAPPED; return n; }

const char* Game::objective() const {
    if (race >= 0) return kRaces[race].name;
    if (mission) return mission->steps[stepNo].goal;
    if (offer) return "Somebody needs help!";
    return save.storyStep < kMissionCount ? "Free roam" : "Patrol the city";
}

void Game::updateMission(const Pad& pad) {
    if (!mission) return;
    const MissionStep& s = mission->steps[stepNo]; stepFrames++;
    if (timeLeft && !--timeLeft) { finishMission(false); return; }
    if (p.events & EV_LAND) landedAt = 0;
    switch (s.type) {
        case S_SAY: if (stepFrames > 30 && !nTalk) advance(); break;
        case S_MOVE: moved += lengthXZ(p.pos - lastPos); if (moved > F(s.n)) advance(); break;
        case S_JUMP: if (p.events & (EV_JUMP | EV_ATTACH)) advance(); break;
        case S_LOOK: if (iabs(wrapAngle(cam.yaw - lookFrom)) > DEG(25) && (pad.held & PAD_L)) advance(); else if (p.swings > 1) advance(); break;
        case S_ATTACH: if (p.events & EV_ATTACH) advance(); break;
        case S_RELEASE: if ((p.events & EV_RELEASE) && p.vel.y > 0) advance(); break;
        case S_CHAIN: stepCount = tmin(p.chain, (int)s.n); if (p.chain >= s.n) advance(); break;
        case S_LAND_AT: if (p.state == ST_GROUND && iabs(p.pos.y - target.y) < F(4) && lengthXZ(p.pos - target) < F(14)) advance(); break;
        case S_NUGGET: if (near(body(p), {target.x, target.y + F(1.2), target.z}, targetRadius)) { events |= GE_NUGGET; popup("GOLDEN NUGGET!", 0); advance(); } break;
        case S_GOTO: if (lengthXZ(p.pos - target) < targetRadius && iabs(p.pos.y - target.y) < F(24)) advance(); break;
        case S_FIGHT: case S_PIGEONS: {
            int left = foesLeft(); stepCount = s.n - left;
            if (!left && stepFrames > 30) advance();
            else if (left) { fx bd = F(9999); for (Foe& f : foes) if (f.state != FOE_NONE && f.state != FOE_WRAPPED) { fx d = length(f.pos - p.pos); if (d < bd) { bd = d; target = f.pos; } } }
            break;
        }
        case S_CAT: if (near(body(p), prop, F(2.4))) { popup("YOINK!", 1); advance(); } break;
        case S_BALLOON:
            prop.y += dt(F(T.littleHero ? 0.25 : 0.9)); prop.x += dt(fsin(stepFrames * 90)); target = prop;
            if (near(body(p), prop, F(3.2))) { popup("GOTCHA!", 1); advance(); }
            else if (prop.y > F(110)) finishMission(false);
            break;
        case S_TROLLEY: {                                  // rattles along the street grid, turning at junctions
            Vec n = prop + dt(propVel);
            bool alongZ = propVel.z != 0; fx cur = alongZ ? prop.z : prop.x, nx = alongZ ? n.z : n.x;
            if ((cur >> CELL_SHIFT) != (nx >> CELL_SHIFT) && cur != nx) {
                fx line = tmax(cur, nx) & ~((1 << CELL_SHIFT) - 1);
                fx sp = F(T.littleHero ? 7 : 10); Vec at = alongZ ? Vec{prop.x, 0, line} : Vec{line, 0, prop.z};
                for (int k = 0; k < 8; k++) { s32 a = rng.range(4) * (TURN / 4); Vec d = yawDir(a); Vec ahead = at + d * F(60); if (overLand(ahead.x, ahead.z) && ahead.x > F(60) && ahead.z > F(60) && ahead.x < F(380) && ahead.z < F(452) && (d.x != -((propVel.x > 0) - (propVel.x < 0)) * ONE || !d.x)) { propVel = {mul(d.x, sp), 0, mul(d.z, sp)}; break; } }
                n = at + dt(propVel);
            }
            prop = n; propYaw = fatan2(propVel.x, propVel.z); target = prop;
            if (near(body(p), {prop.x, prop.y + F(0.8), prop.z}, F(2.6))) { popup("GOTCHA!", 1); advance(); }
            break;
        }
        case S_DELIVER:
            prop = {p.pos.x, p.pos.y + F(2.1), p.pos.z}; propYaw = p.yaw;
            if (near(p.pos, target, F(6)) && p.state == ST_GROUND) { popup("DELIVERED!", 1); advance(); }
            break;
        default: break;
    }
}

void Game::updateIncidents() {
    if (mission || race >= 0) return;
    if (save.storyStep < kMissionCount && !offer && incidentCooldown == 60 * 8) { startMission(&kMissions[save.storyStep], true); return; }
    if (incidentCooldown > 0) { incidentCooldown--; return; }
    if (!offer) {
        int k = rng.range(kIncidentCount);
        for (int t = 0; t < 20; t++) {
            Vec at = kIncidentOnRoof[k] ? kRoofs[rng.range(kRoofCount)].p : kStreets[rng.range(kStreetCount)]; fx d = lengthXZ(at - p.pos);
            if (d > F(50) && d < F(190)) { offer = &kIncidents[k]; offerAt = at; events |= GE_NEWINCIDENT; break; }
        }
        if (!offer) incidentCooldown = 60;
    } else if (lengthXZ(p.pos - offerAt) < F(26)) startMission(offer, false);
    else if (lengthXZ(p.pos - offerAt) > F(260)) { offer = nullptr; incidentCooldown = 60; }
}

// ---------------------------------------------------------------- races

void Game::updateRaces() {
    if (race < 0) {
        if (mission) return;
        for (int i = 0; i < RACE_COUNT; i++) {
            bool in = near(body(p), kRaces[i].rings[0], F(4.5));
            if (in && raceLast != i) { race = i; ring = 1; raceTime = 0; raceLast = i; offer = nullptr; events |= GE_RACE_START; popup("GO!", 1); say(SP_LILY, "Race on! Fly through every ring!"); }
            else if (!in && raceLast == i && !near(body(p), kRaces[i].rings[0], F(12))) raceLast = -1;
        }
        return;
    }
    const Race& r = kRaces[race]; raceTime++;
    target = r.rings[ring]; hasTarget = true;
    // Rings are generous: anything inside a 5 m sphere counts (6.5 m in Little Hero).
    if (near(body(p), target, T.littleHero ? F(6.5) : F(5))) {
        events |= GE_RING; p.energy = tmin(p.energy + F(20), F(100));
        if (++ring == r.n) {
            bool best = !save.raceBest[race] || (u32)raceTime < save.raceBest[race];
            if (best) save.raceBest[race] = raceTime;
            popup(best ? "NEW BEST TIME!" : "FINISHED!", 1); say(SP_LILY, raceTime < r.par ? "Faster than Dad's van! Officially a legend." : "You made it! Milo is very proud.");
            events |= GE_RACE_END | GE_SAVE; race = -1; hasTarget = false; incidentCooldown = 60 * 10;
        }
    } else if (raceTime > 60 * 240 || lengthXZ(p.pos - target) > F(260)) { race = -1; hasTarget = false; popup("RACE OVER", 2); }
}

// ---------------------------------------------------------------- collectibles

void Game::updateItems() {
    Vec b = body(p); fx r = T.littleHero ? F(3.2) : F(2.3);
    // An eighth of the list per tick would miss fast fly-bys, so check everything with a cheap test first.
    for (int i = 0; i < kItemCount; i++) {
        const Item& it = kItems[i]; fx dx = it.p.x - b.x;
        if (dx > r || dx < -r) continue;
        fx dz = it.p.z - b.z, dy = it.p.y - b.y;
        if (dz > r || dz < -r || dy > r || dy < -r || taken(i)) continue;
        save.items[i >> 5] |= 1u << (i & 31); counts[it.kind]++;
        p.energy = tmin(p.energy + F(10), F(100));
        if (it.kind == ITEM_ROCK) events |= GE_ROCK;
        else if (it.kind == ITEM_NUGGET) { events |= GE_NUGGET | GE_SAVE; popup("GOLDEN NUGGET!", 0); }
        else { events |= GE_SOCK | GE_SAVE; popup("MISSING SOCK!", 0); if (counts[ITEM_SOCK] == 1) say(SP_MUM, "A sock! Where was it? Actually, don't tell me."); }
    }
    if (sniffFrames && !--sniffFrames) sniffing = false;
}
void Game::milo() {
    int best = -1; fx bd = F(9999);
    for (int i = 0; i < kItemCount; i++) if (!taken(i)) { fx d = length(kItems[i].p - p.pos); if (d < bd) { bd = d; best = i; } }
    if (best < 0) { say(SP_MILO, "Woof! (Milo has found everything. EVERYTHING.)"); return; }
    sniff = kItems[best].p; sniffing = true; sniffFrames = 60 * 20;
    static const char* const w[ITEM_KINDS] = {"Woof! (Moon Rock! Follow the cyan arrow.)", "Woof woof! (GOLDEN NUGGET! Follow the cyan arrow!)", "Sniff... woof. (A sock. A very old sock.)"};
    say(SP_MILO, w[kItems[best].kind]);
}

// ---------------------------------------------------------------- crooks and combat

void Game::spawnFoes(int n, Vec at, bool pigeons) {
    for (int i = 0; i < MAX_FOES; i++) {
        Foe& f = foes[i]; f = Foe(); if (i >= n) continue;
        s32 a = i * TURN / n; Vec d = yawDir(a);
        f.state = FOE_IDLE; f.pigeon = pigeons; f.hp = pigeons ? 1 : T.littleHero ? 2 : 3;
        f.pos = at + d * F(pigeons ? 5 : 3.5); if (pigeons) f.pos.y = at.y + F(1.5 + i % 3);
        f.home = f.pos; f.yaw = a + TURN / 2;
    }
}
void Game::hurt(Vec from) {
    if (invuln) return;
    Vec d = p.pos - from; fx l = lengthXZ(d); Vec n = l ? scaled({d.x, 0, d.z}, ONE, l) : Vec{ONE, 0, 0};
    p.vel = n * F(9); p.vel.y = F(6); invuln = 70; events |= GE_HURT; popup("OOF!", 2); regen = 0;
    if (!T.littleHero && --health <= 0) { health = 5; popup("MUM!", 2); p.respawn(); say(SP_MUM, "I'm coming, love! Shake it off."); }
}
void Game::strike(Foe& f, int dmg, Vec dir, bool silk) {
    static const char* const words[] = {"BONK!", "THWOMP!", "YOINK!", "GO AWAY!", "WHOOPS!"};
    f.hp -= dmg; f.vel = dir * F(f.pigeon ? 14 : 7); f.vel.y = F(f.pigeon ? 12 : 5); f.timer = silk ? 150 : 40; f.state = silk ? FOE_STUCK : FOE_HIT;
    events |= GE_HIT; popup(words[rng.range(5)], rng.range(3));
    if (f.hp <= 0) { f.state = FOE_WRAPPED; f.timer = f.pigeon ? 90 : 240; events |= GE_WRAPPED; save.wrapped++; p.energy = tmin(p.energy + F(15), F(100)); }
}
void Game::updateCombat(const Pad& pad) {
    if (invuln) invuln--;
    if (health < 5 && ++regen > 360) { health++; regen = 0; }
    if (comboTimer) comboTimer--; else combo = 0;
    if (silkFrames) silkFrames--;
    // Nearest foe, preferring the direction the player faces or steers.
    int best = -1; fx bd = F(12); Vec f = yawDir(p.yaw);
    for (int i = 0; i < MAX_FOES; i++) {
        if (foes[i].state == FOE_NONE || foes[i].state == FOE_WRAPPED) continue;
        Vec d = foes[i].pos - p.pos; fx l = length(d), w = l; if (dot(d, f) < 0) w += F(3);
        if (w < bd) { bd = w; best = i; }
    }
    target_ = best;
    bool free = p.state == ST_GROUND || p.state == ST_AIR;
    if ((pad.down & PAD_B) && free && attackFrames < 5) {
        if (p.state == ST_AIR && p.airFrames > 12 && (best < 0 || bd > F(6))) { flop = 1; p.vel.y = tmin(p.vel.y, -F(30)); p.vel.x >>= 1; p.vel.z >>= 1; events |= GE_FLOP; popup("BELLY FLOP!", 1); }
        else {
            attackFrames = 14; events |= GE_PUNCH; combo = combo % 3 + 1; comboTimer = 50;
            if (best >= 0 && bd < F(9)) { Vec d = foes[best].pos - p.pos; fx l = length(d); if (l > F(1.2)) { p.vel = scaled(d, F(15), l); if (p.state == ST_AIR) p.vel.y += F(3); } p.yaw = fatan2(d.x, d.z); }
        }
    }
    if (attackFrames) {
        attackFrames--;
        if (best >= 0 && attackFrames && near(p.pos, foes[best].pos, F(2.2)) && foes[best].state != FOE_HIT) {
            Vec d = foes[best].pos - p.pos; d.y = 0; fx l = length(d); strike(foes[best], combo == 3 ? 2 : 1, l ? scaled(d, ONE, l) : f, false); p.vel = p.vel * F(0.2); attackFrames = 1;
        }
    }
    if (flop && p.grounded) { flop = 0; events |= GE_HIT; popup("THWOMP!", 1); for (Foe& e : foes) if (e.state != FOE_NONE && e.state != FOE_WRAPPED && near(e.pos, p.pos, F(5.5))) { Vec d = e.pos - p.pos; d.y = 0; fx l = length(d); strike(e, 2, l ? scaled(d, ONE, l) : f, false); } }
    if (p.state == ST_SWING) flop = 0;
    if ((pad.down & PAD_Y) && free && best >= 0 && bd < F(12)) {
        Vec d = foes[best].pos - p.pos; fx l = length(d); silkTo = foes[best].pos; silkTo.y += F(1); silkFrames = 14; events |= GE_SILKSHOT; p.yaw = fatan2(d.x, d.z);
        strike(foes[best], foes[best].state == FOE_STUCK ? 9 : 1, l ? scaled(d, ONE, l) : f, true); popup("STICKY!", 0);
    }
}
void Game::updateFoes() {
    for (int i = 0; i < MAX_FOES; i++) {
        Foe& f = foes[i]; if (f.state == FOE_NONE) continue;
        if (f.timer) f.timer--;
        Vec d = p.pos - f.pos; fx l = lengthXZ(d); Vec toP = l ? scaled({d.x, 0, d.z}, ONE, l) : Vec{0, 0, 0};
        if (f.pigeon) {
            s32 a = (frame * 160 + i * 5200) & (TURN - 1);
            if (f.state == FOE_WRAPPED) { f.pos = f.pos + dt(Vec{fsin(a) * 6, F(9), fcos(a) * 6}); if (!f.timer) f.state = FOE_NONE; continue; }
            Vec c = f.home; f.pos = {c.x + fsin(a) * 3, c.y + fsin(a * 2), c.z + fcos(a) * 3}; f.yaw = a + TURN / 4; f.state = FOE_IDLE;
            if (near(body(p), f.pos, F(2.2))) strike(f, 1, toP * -ONE, false);       // flying through them shoos them too
            continue;
        }
        fx floor = floorBelow(f.pos.x, f.pos.z, f.pos.y + F(1));
        f.vel.y -= dt(F(25)); f.pos.y += dt(f.vel.y); if (f.pos.y <= floor) { f.pos.y = floor; f.vel.y = 0; }
        if (f.state == FOE_HIT || f.state == FOE_WRAPPED || f.state == FOE_STUCK) {
            Vec n = f.pos + dt(Vec{f.vel.x, 0, f.vel.z}), at = {f.pos.x, f.pos.y + F(0.8), f.pos.z}; if (!raycast(at, {n.x, at.y, n.z}, nullptr)) { f.pos.x = n.x; f.pos.z = n.z; }
            f.vel.x = mul(f.vel.x, F(0.9)); f.vel.z = mul(f.vel.z, F(0.9));
            if (!f.timer) f.state = f.state == FOE_WRAPPED ? FOE_NONE : FOE_CHASE;
            continue;
        }
        bool level = iabs(d.y) < F(3); Vec go = {0, 0, 0};
        if (f.state == FOE_IDLE) { if (l < F(15) && level) f.state = FOE_CHASE; f.yaw += DEG(0.4); }
        else if (f.state == FOE_CHASE) {
            if (l > F(24) || !level) { Vec h = f.home - f.pos; fx hl = lengthXZ(h); if (hl > F(1)) go = scaled({h.x, 0, h.z}, F(3), hl); if (l > F(60)) f.state = FOE_IDLE; }
            else if (l > F(1.7)) go = toP * F(T.littleHero ? 2.6 : 4);
            else if (!f.timer) { f.state = FOE_WINDUP; f.timer = T.littleHero ? 60 : 36; }
            if (l < F(24)) f.yaw = fatan2(toP.x, toP.z);
        } else if (f.state == FOE_WINDUP && !f.timer) { if (l < F(2.1) && level) hurt(f.pos); f.state = FOE_CHASE; f.timer = T.littleHero ? 110 : 60; }
        for (int k = 0; k < MAX_FOES; k++) if (k != i && foes[k].state != FOE_NONE) { Vec s = f.pos - foes[k].pos; fx sl = lengthXZ(s); if (sl < F(1.4) && sl > 0) go = go + scaled({s.x, 0, s.z}, F(2), sl); }
        Vec n = f.pos + dt(go), at = {f.pos.x, f.pos.y + F(0.8), f.pos.z};
        if ((go.x || go.z) && !raycast(at, Vec{n.x, at.y, n.z} + go * F(0.15), nullptr)) { f.pos.x = n.x; f.pos.z = n.z; }
    }
}

// ---------------------------------------------------------------- tick

void Game::step(const Pad& in) {
    events = 0; frame++; Pad pad = in; lastPos = p.pos;
    if (attackFrames > 4 && p.state == ST_GROUND) pad.held &= ~(PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT);
    if ((pad.held & PAD_Y) && foesLeft() && target_ >= 0) pad.held &= ~PAD_Y;        // Y means silk when a crook is close
    p.step(pad, cam.yaw);
    if (p.events & EV_SPLASH) { popup("SPLASH!", 1); flop = 0; }
    updateCombat(in); updateFoes(); updateMission(in); updateRaces(); updateIncidents(); updateItems();
    cam.step(p, pad);
    if (p.topSpeed > save.topSpeed) save.topSpeed = p.topSpeed;
    if (p.bestChain > save.bestChain) save.bestChain = p.bestChain;
    if (p.events & EV_ATTACH) save.swings++;
    if (nTalk && --talk[0].frames <= 0) { for (int i = 1; i < nTalk; i++) talk[i - 1] = talk[i]; if (--nTalk) events |= GE_TALK; }
    if (pop.frames) pop.frames--;
}
