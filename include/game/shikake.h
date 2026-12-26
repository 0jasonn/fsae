#ifndef GAME_SHIKAKE_H
#define GAME_SHIKAKE_H

// Switch-block ("shikake") module (src/game/shikake.cpp). Callees and data that functions.h does not declare yet.
#include "engine/functions.h"

// One 0x18-byte shikake record (shikakeWorks is an array of them). Fields not yet understood are unk_*.
typedef struct SHIKAKEWORK_ {
    /* 00 */ u8 shape; // shape of the block: 1-4 big block (shikake_bigblock), 5-8 sliding block (shikake_slideblock)
    /* 01 */ u8 pushDir; // direction of the push (0, 2, 4 or 6)
    /* 02 */ u8 partsNeeded; // number of parts the record waits for (the cell count of the block); 1 is checked by shikake_req_check
    /* 03 */ u8 partsArrived; // number of parts that have reported in so far
    /* 04 */ u16 layer; // map layer bits (record word & 0xc000)
    /* 06 */ u16 key;
    /* 08 */ Entity *objs[4]; // objects checked by shikake_playercheck
} SHIKAKEWORK;

extern u8 shikakeRecordCount; // number of records in shikakeRecords
extern u8 shikakeWorkCount; // number of records in shikakeWorks
extern SHIKAKEWORK shikakeWorks[8];

void shikake_bigblock(u32 *record); // 0x02022110 (src/game/shikake_2.cpp)
void shikake_slideblock(u32 *record); // 0x020227b4 (src/game/shikake_2.cpp)
void ShikakeInit(void);
BOOL shikake_req_check(SHIKAKEWORK *req); // original shikake_req_check(SHIKAKEWORK_*), C++ linkage
BOOL shikake_playercheck(SHIKAKEWORK *req); // 0x020220c0, original shikake_playercheck(SHIKAKEWORK_*), C++ linkage

// Thumb helper inside the GetCellKind area (0x02083e68, plain symbol): the kind of the cell of a map layer.
extern "C" u16 func_02083e68(u16 cell, u16 layer);

extern u32 shikakeRecords[]; // 8 byte records: [0] cell / layer / direction word, [1] entity pointer

#endif
