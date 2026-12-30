#include <fat.h>
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "save/saveio.h"
static bool mounted; static char path[40];
bool saveMount() { mounted = fatInitDefault(); if (mounted) { const char* d = fatGetDefaultDrive(); snprintf(path, sizeof path, "%sSpooderMoon.sav", d ? d : "fat:/"); } return mounted; }
void saveLoad(SaveData& s) {
    SaveData slots[2]; memset(slots, 0, sizeof slots);
    if (mounted) if (FILE* f = fopen(path, "rb")) { size_t n = fread(slots, 1, sizeof slots, f); (void)n; fclose(f); }
    saveChoose(slots, s);
}
bool saveStore(SaveData& s) {
    s.sequence++; saveSeal(s); if (!mounted) return false;
    FILE* f = fopen(path, "r+b");
    if (!f) { f = fopen(path, "wb"); if (!f) return false; SaveData z; memset(&z, 0, sizeof z); fwrite(&z, sizeof z, 1, f); fwrite(&z, sizeof z, 1, f); }
    bool ok = !fseek(f, (s.sequence & 1) * sizeof(SaveData), SEEK_SET) && fwrite(&s, sizeof s, 1, f) == 1;
    return !fclose(f) && ok;
}
