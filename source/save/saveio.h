#pragma once
#include "save/savedata.h"
bool saveMount();                    // false when there is no writable card
void saveLoad(SaveData& s);          // always leaves valid data in s
bool saveStore(SaveData& s);         // writes the older of the two slots, so a power cut cannot lose both
