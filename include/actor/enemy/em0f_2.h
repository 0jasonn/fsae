#ifndef ACTOR_ENEMY_EM0F_2_H
#define ACTOR_ENEMY_EM0F_2_H

#include "engine/entity.h"

// Actor em0f (src/actor/enemy/em0f.cpp): attack, homing and vacuum states.

// Direction from one point to another (GBA code)
u8 CalculateDirectionTo(s16 x, s16 y, s16 a, s16 b);

typedef struct Vars_Em0f {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *aimTarget;      // EmGetAimPl() result, retargeted by homingMoveSet
    /* 68 */ u8 unk_68[8];
    /* 70 */ u16 homingTimer;        // counts down the homing phase, 0 starts the attack
    /* 72 */ u8 dashCount;           // speed-change cycles left before homingMoveSet picks a new aim
    /* 73 */ u8 unk_73;
    /* 74 */ u16 accel;              // added to speed every 8 frames by spdchange
    /* 76 */ u8 attackMode;          // low nibble kept across states, bit 0 set in em0f_vacuumWait
    /* 77 */ u8 darumaTimer;         // frames of the daruma wait, then the phase-2 steps
    /* 78 */ u8 unk_78[4];
    /* 7c */ u8 tatsumakiCount;      // whirlwind children spawned by em0f_setTatsumaki
    /* 7d */ u8 vacuuming;              // set by vacuumSet, cleared by em0f_vacuum
    /* 7e */ u8 unk_7e;              // checked by em0f_vacuum
    /* 7f */ u8 darumaMode;          // non-zero: darumaMgr takes over the update
} Vars_Em0f;

#include "engine/map_state.h"
#include "engine/cockpit_state.h"

// Functions of em0f.cpp
void spdchange(Entity *e);
void homingMoveSet(Entity *e);
void vacuumSet(Entity *e);
void thunderSet(Entity *e);
void homingSet(Entity *e);

#endif
