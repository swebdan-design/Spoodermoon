// Versioned, checksummed save data. Portable so the validation can be tested on the host.
#pragma once
#include "core/fx.h"
constexpr u32 SAVE_MAGIC = 0x4E4D5053;        // "SPMN"
constexpr u16 SAVE_VERSION = 1;
constexpr int RACE_COUNT = 3, SAVE_ITEM_WORDS = 8;
struct SaveData {
    u32 magic; u16 version, size; u32 sequence;
    // progress
    u32 items[SAVE_ITEM_WORDS];                // one bit per collectible in kItems
    u16 storyStep;                             // issues completed
    u16 incidents; u16 wrapped;                // rescues done, crooks wrapped
    u32 raceBest[RACE_COUNT];                  // 60ths of a second, 0 = none
    s32 topSpeed; u32 swings; u16 bestChain;
    // settings
    u8 littleHero, autoForward, musicVol, sfxVol, camSens, seenIntro, autoComic, chosenMode;
    u32 crc;                                   // CRC32 of everything above
};
u32 crc32(const void* data, int len);
void saveDefaults(SaveData& s);
void saveSeal(SaveData& s);                    // stamps the header and checksum
bool saveValid(const SaveData& s);
// Picks the newest valid copy of two slots, or resets to defaults. Returns the slot used, or -1.
int saveChoose(const SaveData slots[2], SaveData& out);
