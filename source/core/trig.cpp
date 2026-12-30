#include "core/fx.h"
#include "sin_table.h"      // generated: 1025 samples of a quarter turn, 0..8192

fx fsin(s32 a) {
    a &= TURN - 1;
    bool neg = a >= TURN / 2;
    if (neg) a -= TURN / 2;
    if (a > TURN / 4) a = TURN / 2 - a;
    int i = a >> 3, f = a & 7;
    fx v = kSin[i] + (((kSin[i + (f ? 1 : 0)] - kSin[i]) * f) >> 3);
    return neg ? -v : v;
}
fx fcos(s32 a) { return fsin(a + TURN / 4); }

s32 fatan2(fx y, fx x) {
    if (!x && !y) return 0;
    fx ax = iabs(x), ay = iabs(y);
    bool sw = ay > ax;
    fx r = sw ? fdiv(ax, ay) : fdiv(ay, ax);           // 0..1
    // atan(r) = r * (pi/4 + 0.273 (1 - r)), scaled to 4096 units per eighth turn; error under 0.25 degrees
    fx k = ONE + mul(F(0.273 * 4 / 3.14159265), ONE - r);
    s32 a = mul(r, k);
    if (sw) a = TURN / 4 - a;
    if (x < 0) a = TURN / 2 - a;
    return y < 0 ? -a : a;
}
