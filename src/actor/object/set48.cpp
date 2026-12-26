#include "engine/functions.h"
#include "global.h"
#include "engine/em12_type_masks.h"
#include "actor/enemy/delprt.h"
#include "actor/object/pot.h"
#include "actor/object/set48.h"
#include "actor/object/setcommon.h"
#include "actor/object/set48_actions.h"

// set48.cpp: 0x0206f3e4 .. 0x0206f680, 4 functions. Address -> name:
//   0x0206f3e4 Set48, 0x0206f400 set48_init, 0x0206f544 set48_move, 0x0206f5a8 set48_move2

// Set48 family (module set48), 0x0206f3e4 .. 0x0206f400 (dispatcher).
// Address -> name: 0x0206f3e4 Set48

// Action table of Set48, set48Table
extern const EntityFunc set48Table[];

void Set48(Entity *e) {
    set48Table[e->action](e);
}

// set48_init, 0x0206f400: the switch takes its flag bit from its type, optionally a second flag mask from type2 (then
// it waits for a hit), picks the palette from the current area flags, and rewrites the cell under it.
void set48_init(Entity *e) {
    Vars_Set48Switch *v = VARS(Vars_Set48Switch, e);
    u16 palette;
    u32 zero = 0;

    e->action = 1;
    e->spriteSettings.draw = 1;
    v->typeBits = flagBits[e->type];
    if (e->type2 != 0xff) {
        v->selectMask = ParseTypeBits(e->type2);
        e->action = 2;
    }
    if (v->typeBits & em12_typeMasks[e->areaIndex]) {
        palette = 0x8001;
    } else {
        palette = 0x8000;
    }
    e->spriteSettings.palette = palette;
    e->hitbox = data_020db0bc;
    e->hitType = 0x39;
    e->collisionMask = 0x21aa;
    e->statusFlags = 0x99;
    e->hurtType = 0x3f;
    InitAnimationForceUpdate(e, zero);
    SetTileIndex(zero, MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI), e->layer);
    SetCollisionData(0xf, MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI), e->layer);
}

typedef struct Vars_Set48 {
    u8 unk_00[0x52];
    u8 cellIndex;
    u8 unk_53[0xd];
    u32 typeMask;
    u8 unk_64[0x14];
    u32 savedBits;
    u32 otherBits;
} Vars_Set48;

void set48_move(Entity *e) {
    Vars_Set48 *v = VARS(Vars_Set48, e);
    u8 index;
    u32 mask;
    u32 bits;
    int bank;

    if ((e->contactFlags & 0x80) == 0) {
        return;
    }
    em12_typeMasks[v->cellIndex] ^= v->typeMask;
    if (v->typeMask & em12_typeMasks[v->cellIndex]) { bank = 0x8001; } else { bank = 0x8000; }
    e->spriteSettings.palette = bank;
    e->iframes = 0xe8;
    EnqueueSFX(0x16);
}

// Set48 switch actor (module set48). Address -> name:
//   0x0206f5a8 set48_move2 (original name)

#define SWITCH(e) VARS(Vars_Set48Switch, e)

// When hit, merges its bits into the area flags; whenever the flags of its type bits change, updates the palette
// of the sprite and plays the sound.
void set48_move2(Entity *e) {
    if (e->contactFlags & 0x80) {
        em12_typeMasks[e->areaIndex] =
            SWITCH(e)->typeBits ^ (em12_typeMasks[e->areaIndex] & ~(SWITCH(e)->selectMask ^ SWITCH(e)->typeBits));
        SWITCH(e)->lastMasks = em12_typeMasks[e->areaIndex];
        e->spriteSettings.palette = (SWITCH(e)->typeBits & em12_typeMasks[e->areaIndex]) ? 0x8001 : 0x8000;
        e->iframes = 0xe8;
        EnqueueSFX(0x16);
    }
    if (((SWITCH(e)->lastMasks ^ em12_typeMasks[e->areaIndex]) & SWITCH(e)->typeBits) == 0) {
        return;
    }
    e->spriteSettings.palette = (SWITCH(e)->typeBits & em12_typeMasks[e->areaIndex]) ? 0x8001 : 0x8000;
    SWITCH(e)->lastMasks = em12_typeMasks[e->areaIndex];
    EnqueueSFX(0x16);
}
