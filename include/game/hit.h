#ifndef GAME_HIT_H
#define GAME_HIT_H

#include "engine/functions.h"

// Original names with signature (C++ linkage)
BOOL hit_rupeelike(Entity *e, Entity *t, u8 mode);
BOOL hit_icerobe(Entity *e, Entity *t, u8 mode);

// Hit handlers without an original name (plain names, C linkage)
extern "C" {
BOOL hit_none(Entity *e, Entity *t, u8 mode);   // was hit_none
BOOL hit_shield(Entity *e, Entity *t, u8 mode); // was FS_UnloadOverlayImage (misnamed), 0x02024b28
}

typedef BOOL (*HitFunc)(Entity *e, Entity *t, u8 mode);
extern const HitFunc hitHandlerTable[]; // read by CheckHits (gba/gba_cell.s)
extern const u8 hitHandlerIndex[];

u8 decVital(Entity *e, Entity *t); // 0x020248f0, defined in hit.cpp
void shiledCheck(Entity *e, Entity *t);
void nakamaCheckTgtOnly(Entity *e, Entity *t);
void nakamaCheck(Entity *e, Entity *t);
void setKokin(Entity *e, Entity *t);

#endif
