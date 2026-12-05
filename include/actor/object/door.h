#ifndef ACTOR_OBJECT_DOOR_H
#define ACTOR_OBJECT_DOOR_H

#include "engine/functions.h"

// Door actor fields past the shared Entity header.
typedef struct Vars_Door {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 cell; // cell index of the door
    /* 7a */ u8 unk_7a[2];
    /* 7c */ u16 foundCell; // cell found by srchDoor, 0xffff when none
    /* 7e */ u16 flags; // bit 0: door type check, bit 1: set by doorCheck when func_02083cdc returns 0x5c
} Vars_Door;

typedef struct SrchEntry {
    u16 first;
    u16 second;
    u16 third;
    u16 fourth;
} SrchEntry;

extern const s16 cellDeltaTable[];      // cell step per kind (x 4 kinds)
extern const SrchEntry data_020d9324[]; // cells to look for, per kind

void srchDoor(Entity *e);   // 0x02061d0c
BOOL DoorTypeCheck(Entity *e);

#endif
