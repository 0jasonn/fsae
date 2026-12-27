#ifndef ACTOR_OBJECT_SET09_H
#define ACTOR_OBJECT_SET09_H

#include "engine/entity.h"

typedef struct Vars_Set09 {
    /* 00 */ u8 unk_00[0x62];
    /* 62 */ u16 spawnCount; // number of spawned objects, incremented by set6b_setenemy
    /* 64 */ u16 usedSlotBits;     // bit word, OR-ed with flagBits[slot]; passed to CountBits / FindFirstClearBit
    /* 66 */ u8 unk_66[2];
    /* 68 */ u32 typeBits;   // bits from ParseTypeBits(type), tested against em12_typeMasks[areaIndex]
    /* 6c */ u8 unk_6c[4];
    /* 70 */ const u16 *info; // table from GetInfoAdrs, 8-byte entries ended by 0xffff
} Vars_Set09;

void set09_swon(Entity *e); // 0x02062e30

#endif
