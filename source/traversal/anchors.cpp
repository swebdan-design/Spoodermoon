#include "traversal/player.h"

int selectAnchor(const AnchorQuery& q) {
    constexpr int KEEP = 8;
    int best[KEEP]; fx cost[KEEP]; int n = 0;
    fx sp = lengthXZ(q.vel), maxD = T.maxAnchorDist;
    // Travel direction: explicit steering first, then momentum, then the camera.
    Vec f = q.steering ? q.wish : sp > F(4) ? scaled({q.vel.x, 0, q.vel.z}, ONE, sp) : q.camF;
    fx idealF = q.zip ? F(18) : F(11) + mul(sp, F(0.35));
    fx idealY = q.zip ? F(4) : F(17);
    fx minY = q.zip ? -F(8) : T.minAnchorRise;
    s64 maxD2 = (s64)maxD * maxD;
    for (int cz = cellOf(q.from.z - maxD); cz <= cellOf(q.from.z + maxD); cz++)
    for (int cx = cellOf(q.from.x - maxD); cx <= cellOf(q.from.x + maxD); cx++) {
        int c = cz * CELLS + cx;
        for (int i = gWorld.cellAnchorStart[c]; i < gWorld.cellAnchorStart[c + 1]; i++) {
            Vec d = anchorPos(gWorld.anchors[i]) - q.from;
            if (d.y < minY || d.y > maxD) continue;
            if (iabs(d.x) > maxD || iabs(d.z) > maxD) continue;
            fx df = (fx)(((s64)d.x * f.x + (s64)d.z * f.z) >> 12);
            if (df < F(2)) continue;                                // never behind the travel direction
            if ((s64)d.x * d.x + (s64)d.y * d.y + (s64)d.z * d.z > maxD2) continue;
            fx dl = iabs((fx)(((s64)d.x * f.z - (s64)d.z * f.x) >> 12));
            if (dl > df + F(q.zip ? 2 : 8)) continue;               // too far to the side to be useful
            fx co = iabs(df - idealF) + mul(iabs(d.y - idealY), F(0.7)) + mul(dl, F(1.3));
            if (i == q.recent) co += F(14);
            if (i == q.current) co -= F(4);                         // hysteresis keeps the preview steady
            if (n == KEEP && cost[KEEP - 1] <= co) continue;
            int k = n < KEEP ? n++ : KEEP - 1;          // insertion sort, dropping the worst
            while (k > 0 && cost[k - 1] > co) { cost[k] = cost[k - 1]; best[k] = best[k - 1]; k--; }
            cost[k] = co; best[k] = i;
        }
    }
    // The most promising few get the expensive checks: line of sight and a clear swing path.
    int fallback = -1;
    for (int k = 0; k < n; k++) {
        Vec a = anchorPos(gWorld.anchors[best[k]]);
        if (raycast(q.from, a, nullptr)) continue;
        if (q.zip) return best[k];
        Vec low = {a.x, 0, a.z};                 // where the arc bottoms out, moved back towards the travel line
        Vec d = a - q.from; fx df = dot({d.x, 0, d.z}, f);
        low.x = (low.x + q.from.x + mul(f.x, df)) >> 1; low.z = (low.z + q.from.z + mul(f.z, df)) >> 1;
        low.y = q.from.y - F(2);
        if (raycast(q.from, low, nullptr)) { if (fallback < 0) fallback = best[k]; continue; }
        return best[k];
    }
    return fallback;
}
