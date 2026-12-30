#include "save/savedata.h"
#include <stddef.h>
#include <string.h>
u32 crc32(const void* data, int len) {
    const u8* p = (const u8*)data; u32 c = ~0u;
    while (len--) { c ^= *p++; for (int i = 0; i < 8; i++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1))); }
    return ~c;
}
void saveDefaults(SaveData& s) {
    memset(&s, 0, sizeof s);
    s.littleHero = 1; s.musicVol = 7; s.sfxVol = 9; s.camSens = 3;
    saveSeal(s);
}
void saveSeal(SaveData& s) { s.magic = SAVE_MAGIC; s.version = SAVE_VERSION; s.size = sizeof s; s.crc = crc32(&s, offsetof(SaveData, crc)); }
bool saveValid(const SaveData& s) {
    return s.magic == SAVE_MAGIC && s.version == SAVE_VERSION && s.size == sizeof s && s.crc == crc32(&s, offsetof(SaveData, crc))
        && s.musicVol <= 10 && s.sfxVol <= 10 && s.camSens >= 1 && s.camSens <= 5 && s.littleHero <= 1;
}
int saveChoose(const SaveData slots[2], SaveData& out) {
    int best = -1;
    for (int i = 0; i < 2; i++) if (saveValid(slots[i]) && (best < 0 || (s32)(slots[i].sequence - slots[best].sequence) > 0)) best = i;
    if (best < 0) saveDefaults(out); else out = slots[best];
    return best;
}
