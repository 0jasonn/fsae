#ifndef UI_OPDEMO_H
#define UI_OPDEMO_H

// Opening demo: helpers it uses.
#include "engine/functions.h"
#include "game/keyread.h"

void PutNPC(u8 index);                  // original PutNPC(unsigned char), frees an NPC slot from npcWorks

// Engine and player helpers.
void RotateObjWork(u8 list);            // original RotateObjWork(unsigned char), 0x0204c1ec
extern u8 data_0212c4e8;                // byte cleared at the start of AfterPlayer
#include "engine/frame_counter.h"
#include "engine/palette_buff.h"

extern "C" {
void bunshin_set(void);
void op_scene_01(void);
}

#endif
