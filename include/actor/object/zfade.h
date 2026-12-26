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

// Zelda fade parameters, one record per fade type (e->type of the fade window).
typedef struct ZeldaFadeEntry {
    /* 00 */ u16 paletteA;
    /* 02 */ u16 paletteB;
    /* 04 */ u16 start;      // start value of the phase and the duration
    /* 06 */ u16 velocity;   // initial velocity
    /* 08 */ u16 accel;      // velocity change per frame
    /* 0a */ u16 accumInit;  // initial accumulator
    /* 0c */ u16 vel2Init;   // initial second velocity
    /* 0e */ u16 accel2Init; // second velocity change per frame
    /* 10 */ u16 windowA;    // first argument of InitCircleWindow, high byte taken from displayState
    /* 12 */ u16 windowB;
} ZeldaFadeEntry;
extern ZeldaFadeEntry zeldaFadeTable[];
extern u8 zeldaFadeFlag;                      // 1 while no fade partner is active
extern const EntityFunc zfade_typeHandlers[]; // indexed by e->type

void zfade_init(Entity *e);     // 0x0205b768
void zfade_move(Entity *e);     // 0x0205b800
void zfadeDispatch(Entity *e);  // 0x0205b988

#endif
