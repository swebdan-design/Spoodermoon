#pragma once
#include "core/fx.h"
enum ItemKind { ITEM_ROCK, ITEM_NUGGET, ITEM_SOCK, ITEM_KINDS };
struct Item { u8 kind; Vec p; };
extern const Item kItems[];
extern const int kItemCount;
enum Landmark { LM_HOUSE, LM_SPOON, LM_NUGGET, LM_LONGLEGS, LM_WATER, LM_PIGEON, LM_BRIDGE, LM_LAB, LM_COUNT };
extern const Vec kLandmarks[];
extern const char kDistrict[];
