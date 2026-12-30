// Static city: axis-aligned solid boxes and silk anchors, indexed by 64 m cells.
#pragma once
#include "core/fx.h"

constexpr int CELLS = 8;                       // the city is CELLS x CELLS cells
constexpr int CELL_SHIFT = 18;                 // 64 m in 20.12
constexpr fx CITY = (fx)CELLS << CELL_SHIFT;   // 512 m
constexpr fx SEA_LEVEL = F(-3);

struct Box { fx x0, y0, z0, x1, y1, z1; };
struct Anchor { s16 x, y, z; s16 box; };       // position in 1/16 m, owning box
static inline Vec anchorPos(const Anchor& a) { return {a.x << 8, a.y << 8, a.z << 8}; }

struct World {
    const Box* boxes; int nBoxes;
    const u16* cellBoxStart; const u16* cellBoxes;     // CELLS*CELLS+1 offsets
    const Anchor* anchors; int nAnchors;
    const u16* cellAnchorStart;                        // anchors are sorted by cell
};
extern World gWorld;
void worldInit();

static inline int cellOf(fx v) { return clampv(v >> CELL_SHIFT, 0, CELLS - 1); }
extern u32 gWaterCells[2];                              // one bit per cell
static inline bool overLand(fx x, fx z) {
    if (x < 0 || z < 0 || x >= CITY || z >= CITY) return false;
    int c = cellOf(z) * CELLS + cellOf(x);
    return !((gWaterCells[c >> 5] >> (c & 31)) & 1);
}

struct Hit { fx t; int box; Vec normal; };             // t runs 0..ONE along the segment
// First box hit by the segment, or false. ignoreBox is skipped.
bool raycast(Vec a, Vec b, Hit* hit, int ignoreBox = -1);
// Highest surface at or below y (ground, roof, or SEA_LEVEL over water).
fx floorBelow(fx x, fx z, fx y);
// Boxes overlapping the region. Returns how many were written.
int gatherBoxes(Vec lo, Vec hi, const Box** out, int maxOut);
