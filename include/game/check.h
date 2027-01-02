#ifndef GAME_CHECK_H
#define GAME_CHECK_H

#include "engine/entity.h"

// One slot of the collision check: an object that looks for others, and the objects near it that were found this frame.
// The slots in use form a ring (checkListHead).
typedef struct CheckSlot {
    /* 00 */ struct CheckSlot *prev;
    /* 04 */ struct CheckSlot *next;
    /* 08 */ Entity *entity; // NULL: the slot is free
    /* 0c */ u8 count;       // number of candidates, cleared by CheckInit
    /* 0d */ u8 isFirst;     // added with AddCheckSlotFirst
    /* 0e */ u8 pad_0e[2];
    /* 10 */ Entity *candidates[32];
} CheckSlot;

extern CheckSlot checkSlots[16];
extern CheckSlot *checkListHead;

extern "C" {
void CheckInit(void);
void CheckPlsSet(void);
void CheckHitPairs(void);                  // gba/gba_objwork.s
BOOL HitTestPair(Entity *a, Entity *b);    // C++ version of HitTestPairCore (gba/gba_cell.s), portable build only
}
void RegistCheckTarget(Entity *e); // gba/gba_objwork.s

#endif
