// 20.12 fixed point maths. Bit-exact on the DS and on the host, so the host
// tests exercise the same arithmetic that ships in the ROM.
#pragma once
#include <stdint.h>
#ifdef ARM9
#include <nds.h>
#else
typedef int8_t s8; typedef uint8_t u8; typedef int16_t s16; typedef uint16_t u16;
typedef int32_t s32; typedef uint32_t u32; typedef int64_t s64; typedef uint64_t u64;
#endif

typedef s32 fx;                       // 4096 = one metre, one second, one unit
constexpr fx ONE = 4096;
constexpr fx F(double v) { return (fx)(v * 4096.0 + (v >= 0 ? 0.5 : -0.5)); }
static inline fx mul(fx a, fx b) { return (fx)(((s64)a * b) >> 12); }
static inline fx iabs(fx a) { return a < 0 ? -a : a; }
template <class A, class B> static inline auto tmin(A a, B b) { return a < b ? a : b; }
template <class A, class B> static inline auto tmax(A a, B b) { return a > b ? a : b; }
template <class T, class A, class B> static inline T clampv(T v, A lo, B hi) { return v < (T)lo ? (T)lo : v > (T)hi ? (T)hi : v; }

#ifdef ARM9
static inline fx fdiv(fx a, fx b) { return b ? divf32(a, b) : 0; }
static inline s32 div6432(s64 a, s32 b) { return b ? div64(a, b) : 0; }
static inline u32 usqrt64(u64 v) { return sqrt64(v); }
#else
static inline fx fdiv(fx a, fx b) { return b ? (fx)(((s64)a * 4096) / b) : 0; }
static inline s32 div6432(s64 a, s32 b) { return b ? (s32)(a / b) : 0; }
static inline u32 usqrt64(u64 v) {
    u64 r = 0, bit = 1ull << 62;
    while (bit > v) bit >>= 2;
    while (bit) { if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; } else r >>= 1; bit >>= 2; }
    return (u32)r;
}
#endif

struct Vec { fx x, y, z; };
static inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline Vec operator*(Vec a, fx s) { return {mul(a.x, s), mul(a.y, s), mul(a.z, s)}; }
static inline fx dot(Vec a, Vec b) { return (fx)(((s64)a.x * b.x + (s64)a.y * b.y + (s64)a.z * b.z) >> 12); }
static inline fx length(Vec a) { return (fx)usqrt64((u64)((s64)a.x * a.x + (s64)a.y * a.y + (s64)a.z * a.z)); }
static inline fx lengthXZ(Vec a) { return (fx)usqrt64((u64)((s64)a.x * a.x + (s64)a.z * a.z)); }
static inline Vec scaled(Vec a, fx num, fx den) {      // a * num / den
    if (!den) return a;
    s32 k = div6432((s64)num << 16, den);
    return {(fx)(((s64)a.x * k) >> 16), (fx)(((s64)a.y * k) >> 16), (fx)(((s64)a.z * k) >> 16)};
}
static inline Vec normalized(Vec a) { fx l = length(a); return l ? scaled(a, ONE, l) : Vec{0, 0, 0}; }
static inline Vec lerp(Vec a, Vec b, fx t) { return a + (b - a) * t; }

// Angles: 32768 units per turn. Yaw 0 faces +Z; increasing yaw turns left (towards +X).
constexpr s32 TURN = 32768;
constexpr s32 DEG(double d) { return (s32)(d * 32768.0 / 360.0); }
fx fsin(s32 a);
fx fcos(s32 a);
s32 fatan2(fx y, fx x);
static inline s32 wrapAngle(s32 a) { a &= TURN - 1; return a >= TURN / 2 ? a - TURN : a; }
static inline Vec yawDir(s32 yaw) { return {fsin(yaw), 0, fcos(yaw)}; }
static inline Vec yawRight(s32 yaw) { return {-fcos(yaw), 0, fsin(yaw)}; }

struct Rng {
    u32 s = 0x5B00DE4;
    u32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    s32 range(s32 n) { return (s32)((next() >> 8) % (u32)n); }
};
