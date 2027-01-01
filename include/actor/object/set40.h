#ifndef ACTOR_OBJECT_SET40_H
#define ACTOR_OBJECT_SET40_H

#include "engine/functions.h"

// Actor fields of the Set40 family (file-local overlay).
typedef struct Vars_Set40 {
    /* 00 */ u8 unk_00[0x74];
    /* 74 */ u8 slot;          // index into set40Slots, set from e->type2
    /* 75 */ u8 unk_75;
    /* 76 */ u16 timerValue;   // set40_timers[e->timer] at init
    /* 78 */ u16 savedX;       // x.HALF.HI after the offset is applied
    /* 7a */ u16 savedY;       // y.HALF.HI after the offset is applied
    /* 7c */ u16 value;        // stored into set40Slots[slot] by Set40 in mode 0
    /* 7e */ u16 mode;         // 0 = main, 1 = lift, 2 = nemoto setup
} Vars_Set40;

extern u16 set40Slots[];                  // set40Slots

void nemoto_init(Entity *e);
void nemoto_setdist(Entity *e);

#endif
