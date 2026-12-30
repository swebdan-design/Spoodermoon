// Everything that happens in the city apart from traversal: story issues, incidents, races,
// crooks, collectibles and dialogue. No hardware access, so it runs in the host tests too.
#pragma once
#include "camera/camera.h"
#include "missions/items.h"
#include "save/savedata.h"

enum Speaker : u8 { SP_ALFRED, SP_HERO, SP_MUM, SP_DAD, SP_LUCY, SP_LILY, SP_ELLA, SP_BABY, SP_MILO, SP_VILLAIN, SP_COUNT };
extern const char* const kSpeakerNames[SP_COUNT];

enum StepType : u8 {
    S_SAY,          // text only, continues after it has been read
    S_MOVE, S_JUMP, S_LOOK, S_ATTACH, S_RELEASE, S_CHAIN, S_LAND_AT, S_NUGGET, S_GOTO, S_FIGHT, S_PIGEONS, S_TROLLEY, S_CAT, S_DELIVER, S_BALLOON,
    S_END,
};
enum Place : s8 { PL_NONE = -1 };                 // 0..LM_COUNT-1 are landmarks, 100+n are kRoofs[n], 200+n are kStreets[n]
struct MissionStep { StepType type; s16 n; s16 place; Speaker who; const char* say; const char* goal; s16 seconds; };
struct Mission { const char* title; const MissionStep* steps; };
extern const Mission kMissions[]; extern const int kMissionCount;

struct Roof { Vec p; fx size; };
extern const Roof kRoofs[]; extern const int kRoofCount;
extern const Vec kStreets[]; extern const int kStreetCount;
extern const int kTutorialRoof;
struct Race { const char* name; const Vec* rings; int n; int par; };
extern const Race kRaces[RACE_COUNT];

enum FoeState : u8 { FOE_NONE, FOE_IDLE, FOE_CHASE, FOE_WINDUP, FOE_HIT, FOE_STUCK, FOE_WRAPPED };
struct Foe { FoeState state; bool pigeon; s8 hp; Vec pos, vel, home; s32 yaw; int timer; };
constexpr int MAX_FOES = 8;

enum GameEvent : u32 {
    GE_ROCK = 1, GE_NUGGET = 2, GE_SOCK = 4, GE_STEP = 8, GE_MISSION = 16, GE_HIT = 32, GE_WRAPPED = 64, GE_HURT = 128,
    GE_PUNCH = 256, GE_RACE_START = 512, GE_RING = 1024, GE_RACE_END = 2048, GE_SILKSHOT = 4096, GE_SAVE = 8192, GE_TALK = 16384, GE_FAIL = 32768, GE_FLOP = 65536, GE_NEWINCIDENT = 131072,
};

struct Dialogue { Speaker who; const char* text; int frames; };
struct Pop { const char* text; int frames; u8 colour; };      // comic-book action words

struct Game {
    Player p; Camera cam; SaveData save; Rng rng;
    u32 events, frame;
    // Story or incident in progress
    const Mission* mission; int stepNo, stepFrames, stepCount; bool story;
    int timeLeft;                         // 60ths, 0 = untimed
    Vec target; bool hasTarget; fx targetRadius;
    Vec prop; s32 propYaw; bool propVisible, carrying; Vec propVel; int propKind;     // StepType of the prop
    int incidentCooldown; const Mission* offer; Vec offerAt;            // incident waiting somewhere on the map
    // Races
    int race, ring, raceTime, raceLast;
    Foe foes[MAX_FOES];
    int attackFrames, combo, comboTimer, target_, invuln, health, regen, flop, silkFrames; Vec silkTo;
    int counts[ITEM_KINDS];
    Dialogue talk[4]; int nTalk; Pop pop;
    Vec lastPos; fx moved; s32 lookFrom; int landedAt;
    Vec sniff; bool sniffing; int sniffFrames;                          // Milo pointing at a collectible

    void begin(const SaveData& s);        // applies settings and drops Alfred on his roof
    void applySettings();
    void step(const Pad& pad);            // one 60 Hz tick
    void say(Speaker who, const char* text);
    void skipTalk();
    void popup(const char* t, int colour = 0);
    void startMission(const Mission* m, bool isStory);
    void milo();
    bool taken(int i) const { return (save.items[i >> 5] >> (i & 31)) & 1; }
    int totalItems(int kind) const;
    const char* objective() const;
    int foesLeft() const;
private:
    void enterStep(); void advance(); void finishMission(bool ok); void updateMission(const Pad&);
    void updateItems(); void updateFoes(); void updateCombat(const Pad&); void updateRaces(); void updateIncidents();
    void hurt(Vec from); void strike(Foe& f, int dmg, Vec dir, bool silk);
    void spawnFoes(int n, Vec at, bool pigeons);
    Vec placePos(int place) const;
};
