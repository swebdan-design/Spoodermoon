#pragma once
#include "core/fx.h"
struct CityObj {
    Vec c; fx hx, hy, hz;        // bounding box centre and half extents
    fx ox, oz;                   // origin of the display list
    u32 hi, lo;                  // word offsets into kCityDL (0 = nothing to draw)
    s16 hiDist;                  // switch to `lo` beyond this many metres
};
extern const u32 kCityDL[];
extern const CityObj kCityObjs[];
extern const int kCityObjCount;
