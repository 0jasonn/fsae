#ifndef ACTOR_OBJECT_KENHIKARI_H
#define ACTOR_OBJECT_KENHIKARI_H

#include "engine/functions.h"

// Opening logo sword light: fields past the shared Entity header.
typedef struct Vars_Kenhikari {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 moveCounter; // 16-bit counter, indexes the sine table
    /* 66 */ u16 angleA;
    /* 68 */ u16 angleB;
    /* 6a */ u16 unk_6a;      // accumulator advanced by 0x20000 / subtimer (kenhikari_move), cleared with angleB when the timer runs out
    /* 6c */ u8 phase;        // 0 while approaching, 1 after the first stage
} Vars_Kenhikari;

extern const u8 kenhikari_timerTable[]; // start delay per type2
extern const s16 data_020cc7fc[];       // sine/cosine-style offset pairs read at +0x64/+0x66 by kenhikari_move (types 2)
extern const s16 data_020ca7fc[];       // same, types 0 and 3

void kenhikari_init(Entity *e); // 0x020688f4
void kenhikari_move(Entity *e); // 0x0206897c

#endif
