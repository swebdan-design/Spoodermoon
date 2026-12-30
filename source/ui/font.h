#pragma once
#include "core/fx.h"
struct Font { u8 h, overlap; const u8* w; const u16* off; const u8* px; };      // 0 clear, 1 outline, 2 fill
extern const Font kBig, kMid, kBody;
extern const u16 kUiPalette[16];
enum UiColour { UC_CLEAR, UC_INK, UC_YELLOW, UC_WHITE, UC_ORANGE, UC_CYAN, UC_NAVY, UC_PURPLE, UC_SILVER, UC_GREEN, UC_RED, UC_NAVY2, UC_CREAM, UC_GREY, UC_LILAC, UC_DARK };
