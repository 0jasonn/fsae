#include "engine/functions.h"
#include "global.h"
#include "actor/object/set3c.h"
#include "engine/map_state.h"

// Set3c actor (module set3c). Address -> name:
//   0x0205caf0 Set3c (original name), 0x0205cb54 set3c_init, 0x0205cbec set3c_wait, 0x0205cc3c set3c_move
//   0x0205ccf8 anacheck (original name anacheck(OBJ_WORK_*))

// Actor fields (file-local overlay)
typedef struct Vars_Set3c {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;      // ParseTypeBits(e->type), tested against em12_typeMasks[areaIndex]
    /* 64 */ u8 unk_64[2];
    /* 66 */ u16 lastDirection; // copy of e->direction, a change plays the sound 0x8c
} Vars_Set3c;

#include "engine/em12_type_masks.h"
extern const u32 flagBits[];         // flag bit for each type2
extern const s16 trigTable[];        // sine table, the cosine is 0x40 entries later
extern const EntityFunc data_020d8c18[]; // state table indexed by e->action
extern const u8 data_020d8c04[];     // hitbox of the set3c actor

void Set3c(Entity *e) {
    if (HandleTileHazard(e)) {
        if (e->type2 == 0xff) {
            return;
        }
        em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
        return;
    }
    data_020d8c18[e->action](e);
}

void set3c_init(Entity *e) {
    Vars_Set3c *vars = VARS(Vars_Set3c, e);

    if (e->type == 0xff) {
        e->action = 2;
        e->spriteSettings.draw = 1;
        e->statusFlags = 0x89;
    } else {
        e->action = 1;
        e->statusFlags = 9;
        vars->typeBits = ParseTypeBits(e->type);
    }
    e->hitType = 0x2a;
    e->attackKnockback = 8;
    e->hurtType = 0x38;
    e->collisionMask = 0x21ff;
    e->hitbox = data_020d8c04;
    InitAnimationForceUpdate(e, 0);
    vars->lastDirection = e->direction;
}

void set3c_wait(Entity *e) {
    Vars_Set3c *vars = VARS(Vars_Set3c, e);

    if ((vars->typeBits & em12_typeMasks[e->areaIndex]) != vars->typeBits) {
        return;
    }
    e->action = 2;
    e->spriteSettings.draw = 1;
    e->statusFlags |= 0x80;
    SKemuriSet(e);
}

void set3c_move(Entity *e) {
    Vars_Set3c *vars = VARS(Vars_Set3c, e);

    if (e->contactFlags & 0x80) {
        if (e->contactFlags != 0x80) {
            e->knockbackDuration = (Random() & 7) + 0x40;
        }
        e->direction = e->knockbackDirection;
        e->iframes = 0;
        e->speed = 0x400;
        EnqueueSFX(0x8c);
    }
    if (e->knockbackDuration != 0) {
        int next = e->knockbackDuration - 1;
        if ((u8)next < 0xc) {
            e->speed -= 0x40;
        }
        e->knockbackDuration = next;
        if (ProcessMovement2Reflect(e) != 0 && e->direction != vars->lastDirection) {
            EnqueueSFX(0x8c);
            vars->lastDirection = e->direction;
        }
        if (anacheck(e)) {
            return;
        }
    }
    UpdateAnimationSingleFrame(e);
}

// anacheck, 0x0205ccf8: looks at the map cell 0x10 sub-pixels ahead in the direction the actor is blocked by the wall
// flags (first the 0xee00 flags, then the 0xee ones). If that cell is the 0x4000 kind it turns it into 0x4008, records the
// actor's type2 in em12_typeMasks, removes the actor and returns 1.
#define AHEAD_CELL(x, y) ((((u32)(((x) >> 16) - mapState.originX) >> 4)) | ((u32)(((y) >> 16) - mapState.originY) >> 4 << 6))

#pragma opt_common_subs off
#pragma optimization_level 2
int anacheck(Entity *e) {
    u16 angle;
    s32 y;
    s32 x;

    if (e->wallFlags & 0xee00) {
        angle = (e->wallFlags & 0xe000) ? 0x40 : 0xc0;
        x = e->x.WORD + (trigTable[angle] << 11);
        y = e->y.WORD - (trigTable[angle + 0x40] << 11);
        if (GetCellKind(AHEAD_CELL(x, y), e->layer) == 0x4000) {
            SetTileIndex(0x4008, AHEAD_CELL(x, y), e->layer);
            if (e->type2 != 0xff) {
                em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
            }
            PutObjWork(e);
            return 1;
        }
    }
    if (e->wallFlags & 0xee) {
        angle = (e->wallFlags & 0xe) ? 0 : 0x80;
        x = e->x.WORD + (trigTable[angle] << 11);
        y = e->y.WORD - (trigTable[angle + 0x40] << 11);
        if (GetCellKind(AHEAD_CELL(x, y), e->layer) == 0x4000) {
            SetTileIndex(0x4008, AHEAD_CELL(x, y), e->layer);
            if (e->type2 != 0xff) {
                em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
            }
            PutObjWork(e);
            return 1;
        }
    }
    return 0;
}
