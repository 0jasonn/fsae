#ifndef ACTOR_OBJECT_TREASUREBOX_H
#define ACTOR_OBJECT_TREASUREBOX_H

#include "engine/functions.h"

extern "C" void takaraAddEntry(Entity *e, u8 handlerIndex); // 0x020772f0, defined in actor/object/takara_entry.cpp

// Order of the 12 chest slots before shuffling (treasureBox_initialOrder) and the (x, y) cell pairs of the slots (treasureBox_cells).
typedef struct TreasureOrder {
    u8 slot[12];
} TreasureOrder;
extern const TreasureOrder treasureBox_initialOrder;
extern const u8 treasureBox_cells[];
#include "engine/em12_type_masks.h"

#endif
