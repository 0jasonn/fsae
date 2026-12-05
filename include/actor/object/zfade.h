#ifndef ACTOR_OBJECT_ZFADE_H
#define ACTOR_OBJECT_ZFADE_H

#include "engine/functions.h"

// Zelda fade window actor: its fields past the shared Entity header.
typedef struct Vars_Zfade {
    /* 00 */ u8 unk_00[0x76];
    /* 76 */ s16 duration;   // divisor of the blend step
    /* 78 */ u8 unk_78;
    /* 79 */ s8 accel2;      // per-frame change of vel2
    /* 7a */ s8 vel2;        // second velocity
    /* 7b */ u8 accum;       // accumulates vel2, passed to MakeTriangleWindow
    /* 7c */ s8 accel;       // per-frame change of vel
    /* 7d */ s8 vel;         // velocity
    /* 7e */ s16 phase;      // counts from the start value, 0x1f4 is the upper limit
} Vars_Zfade;

// zeldaFadeTable: ten halfwords per fade type: [2] start/duration, [3] velocity, [4] accel, [5] accumulator, [6] vel2,
// [7] accel2, [8] and [9] the two arguments of InitCircleWindow.
extern u16 zeldaFadeTable[];
extern u8 data_02171d1c;                      // 1 while no fade partner is active
extern const EntityFunc zfade_typeHandlers[]; // indexed by e->type

void zfade_init(Entity *e);     // 0x0205b768
void zfade_move(Entity *e);     // 0x0205b800
void zfadeDispatch(Entity *e);  // 0x0205b988

#endif
