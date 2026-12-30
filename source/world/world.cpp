#include "world/world.h"

static inline bool slab(fx a, fx d, s32 inv, fx lo, fx hi, s32& tn, s32& tf, int axis, int& nAxis) {
    if (iabs(d) < 8) return a > lo && a < hi;
    s32 t0 = (s32)(((s64)(lo - a) * inv) >> 14), t1 = (s32)(((s64)(hi - a) * inv) >> 14);
    if (t0 > t1) { s32 q = t0; t0 = t1; t1 = q; }
    if (t0 > tn) { tn = t0; nAxis = axis; }
    if (t1 < tf) tf = t1;
    return tn < tf;
}

#ifdef ARM9
ITCM_CODE __attribute__((target("arm")))
#endif
bool raycast(Vec a, Vec b, Hit* hit, int ignoreBox) {
    Vec d = b - a;
    fx lox = tmin(a.x, b.x), hix = tmax(a.x, b.x), loz = tmin(a.z, b.z), hiz = tmax(a.z, b.z);
    fx loy = tmin(a.y, b.y), hiy = tmax(a.y, b.y);
    s32 ix = iabs(d.x) < 8 ? 0 : div6432(1ll << 30, d.x);
    s32 iy = iabs(d.y) < 8 ? 0 : div6432(1ll << 30, d.y);
    s32 iz = iabs(d.z) < 8 ? 0 : div6432(1ll << 30, d.z);
    s32 best = 65536; int bestBox = -1, bestAxis = 0;
    for (int cz = cellOf(loz); cz <= cellOf(hiz); cz++) for (int cx = cellOf(lox); cx <= cellOf(hix); cx++) {
        int c = cz * CELLS + cx;
        for (int i = gWorld.cellBoxStart[c]; i < gWorld.cellBoxStart[c + 1]; i++) {
            int bi = gWorld.cellBoxes[i];
            const Box& q = gWorld.boxes[bi];
            if (q.x1 <= lox || q.x0 >= hix || q.z1 <= loz || q.z0 >= hiz || q.y1 <= loy || q.y0 >= hiy) {
                // Degenerate (axis-parallel) segments still need the slab test when strictly inside.
                if (q.x1 < lox || q.x0 > hix || q.z1 < loz || q.z0 > hiz || q.y1 < loy || q.y0 > hiy) continue;
            }
            if (bi == ignoreBox) continue;
            s32 tn = -1, tf = best; int ax = 1;
            if (!slab(a.x, d.x, ix, q.x0, q.x1, tn, tf, 0, ax)) continue;
            if (!slab(a.y, d.y, iy, q.y0, q.y1, tn, tf, 1, ax)) continue;
            if (!slab(a.z, d.z, iz, q.z0, q.z1, tn, tf, 2, ax)) continue;
            if (tf <= 0) continue;
            best = tmax(tn, (s32)0); bestBox = bi; bestAxis = ax;
        }
    }
    if (bestBox < 0) return false;
    if (hit) {
        hit->t = best >> 4; hit->box = bestBox; hit->normal = {0, 0, 0};
        if (bestAxis == 0) hit->normal.x = d.x > 0 ? -ONE : ONE;
        else if (bestAxis == 1) hit->normal.y = d.y > 0 ? -ONE : ONE;
        else hit->normal.z = d.z > 0 ? -ONE : ONE;
    }
    return true;
}

fx floorBelow(fx x, fx z, fx y) {
    fx best = overLand(x, z) ? 0 : SEA_LEVEL;
    int c = cellOf(z) * CELLS + cellOf(x);
    for (int i = gWorld.cellBoxStart[c]; i < gWorld.cellBoxStart[c + 1]; i++) {
        const Box& q = gWorld.boxes[gWorld.cellBoxes[i]];
        if (x > q.x0 && x < q.x1 && z > q.z0 && z < q.z1 && q.y1 <= y && q.y1 > best) best = q.y1;
    }
    return best;
}

int gatherBoxes(Vec lo, Vec hi, const Box** out, int maxOut) {
    int n = 0;
    for (int cz = cellOf(lo.z); cz <= cellOf(hi.z); cz++) for (int cx = cellOf(lo.x); cx <= cellOf(hi.x); cx++) {
        int c = cz * CELLS + cx;
        for (int i = gWorld.cellBoxStart[c]; i < gWorld.cellBoxStart[c + 1]; i++) {
            const Box* q = &gWorld.boxes[gWorld.cellBoxes[i]];
            if (q->x1 <= lo.x || q->x0 >= hi.x || q->z1 <= lo.z || q->z0 >= hi.z || q->y1 <= lo.y || q->y0 >= hi.y) continue;
            bool dup = false;
            for (int k = 0; k < n; k++) if (out[k] == q) dup = true;
            if (!dup && n < maxOut) out[n++] = q;
        }
    }
    return n;
}
