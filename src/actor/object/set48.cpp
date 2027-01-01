#include "engine/functions.h"
#include "global.h"
#include "engine/em12_type_masks.h"
#include "actor/enemy/delprt.h"
#include "actor/object/pot.h"
#include "actor/object/set48.h"
#include "actor/object/setcommon.h"
#include "actor/object/set48_actions.h"

// Actor set48: a switch that is hit to change bits of the area mask and shows their state by its palette.

void set48_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set48_anim0[] = {0, 255, 0, 0x80};

static const u8 set48_hitbox[] = {0, 0, 0, 0, 0, 0, 4, 4, 16}; // hitbox of the switch
static const EntityFunc set48Table[] = {set48_init, set48_move, set48_move2};
extern const u8 *const set48_anims[] = {set48_anim0};

// Runs the handler of the current action.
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
    e->hitbox = set48_hitbox;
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

// When hit, flips the bit of its type in the area mask, updates the palette and plays a sound.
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
