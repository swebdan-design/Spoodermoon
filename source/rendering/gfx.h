// Thin helpers over the geometry engine registers.
#pragma once
#include <nds.h>
#include "core/fx.h"
static inline void gxTex(u32 param, u32 pal) { GFX_TEX_FORMAT = param; GFX_PAL_FORMAT = pal; }
static inline void gxVert(Vec v, int shift = 0) { glVertex3v16(v.x >> shift, v.y >> shift, v.z >> shift); }
static inline u16 rgb8(int r, int g, int b) { return RGB15(r >> 3, g >> 3, b >> 3); }
void vramLoadTextures();
