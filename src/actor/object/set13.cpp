#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set13_cell.h"
#include "actor/object/set13.h"

// Set13 actor (module set13). Address -> name:
//   0x020644cc Set13 (original name)
//   0x020644e8 set13_init (original name)
//   0x020645a4 set13_wait (original name)
//   0x0206461c set13_move0 (original name)
//   0x02064690 set13_move1 (original name)
//   0x02064770 hidari_writecell (original name writecell(OBJ_WORK_*))
//   0x020647d0 hidari_rewritecell (original rewritecell): writes the two saved cell values around the actor's cell
//   0x02064814 cellcheck (original name): nonzero unless all three cells still hold the expected value

void Set13(Entity *e) {
    set13_stateTable[e->action](e);
}

// set13_init, 0x020644e8: takes the animation from bit 1 of type2 and the move step from bit 0, keeps the high
// nibble of type2, remembers the actor's cell in the background map and writes it.
void set13_init(Entity *e) {
    Vars_Set13 *v = VARS(Vars_Set13, e);
    int bg;
    e->animationState = e->type2 & 2;
    InitAnimationForceUpdate(e, e->animationState);
    if (e->type2 & 1) {
        *(u8 *)&v->step = 0xff; // step is stored unsigned
    } else {
        v->step = 1;
    }
    e->type2 = e->type2 >> 4;
    if (e->type2 != 0) {
        v->typeBits = ParseTypeBits(e->type);
    }
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    bg = GetBgBuffAdrs(e->layer);
    v->cellPtr = (u16 *)(bg + 4) +
                 (((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
    hidari_writecell(e);
}

void set13_wait(Entity *e) {
    u32 bits;

    bits = VARS(Vars_Set13, e)->typeBits;
    if (bits != (bits & em12_typeMasks[e->areaIndex])) {
        return;
    }
    if (e->type2 == 1) {
        VARS(Vars_Set13, e)->typeBits = 0;
    }
    e->action = 2;
    e->subtimer = 8;
    hidari_rewritecell(e);
    e->animationState = (e->animationState + VARS(Vars_Set13, e)->step) & 0x3;
    InitAnimationForceUpdate(e, e->animationState);
    EnqueueSFX(0x57);
}

void set13_move0(Entity *e) {
    u8 nextAction;
    u8 timer;
    e->subtimer = e->subtimer - 1;
    if (e->subtimer != 0) {
        return;
    }
    nextAction = 3;
    e->action = nextAction;
    timer = e->timer;
    e->subtimer = timer;
    VARS(Vars_Set13, e)->typeMask76 = VARS(Vars_Set13, e)->typeBits & em12_typeMasks[e->areaIndex];
    e->animationState = (e->animationState + VARS(Vars_Set13, e)->step) & 0x3;
    InitAnimationForceUpdate(e, e->animationState);
    hidari_writecell(e);
    EnqueueSFX(0x57);
}

void set13_move1(Entity *e) {
    if (cellcheck(e)) {
        return;
    }
    switch (e->type2) {
    case 0:
    case 1:
        break;
    case 2:
        if (VARS(Vars_Set13, e)->typeBits != (VARS(Vars_Set13, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            e->action = 1;
            return;
        }
        break;
    case 3:
        if (VARS(Vars_Set13, e)->typeMask76 == (VARS(Vars_Set13, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            e->subtimer = 0xff;
        } else {
            e->subtimer = 1;
        }
        break;
    default:
        break;
    }
    e->subtimer = e->subtimer - 1;
    if (e->subtimer != 0) {
        return;
    }
    e->action = 2;
    e->subtimer = 8;
    hidari_rewritecell(e);
    e->animationState = (e->animationState + VARS(Vars_Set13, e)->step) & 0x3;
    InitAnimationForceUpdate(e, e->animationState);
    EnqueueSFX(0x57);
}

void hidari_writecell(Entity *e) {
    u32 offset;
    s32 dx;
    u16 value;
    u16 *cell;
    u16 *p;
    offset = e->animationState & ~1;
    value = *(const u16 *)((const u8 *)set13_cellValueTable + offset);
    dx = (s8)*(const s16 *)((const u8 *)cellDeltaTable + offset);
    cell = VARS(Vars_Set13, e)->cellPtr;
    p = cell + dx;
    VARS(Vars_Set13, e)->cellValue70 = *p;
    *p = value;
    p = p - dx;
    *p = value;
    p = p - dx;
    VARS(Vars_Set13, e)->cellValue74 = *p;
    *p = value;
}

void hidari_rewritecell(Entity *e) {
    s8 step = *(const s16 *)((const u8 *)cellDeltaTable + (e->animationState & ~1));
    u16 *cell = VARS(Vars_Set13, e)->cellPtr + step;
    *cell = VARS(Vars_Set13, e)->cellValue70;
    cell -= step;
    *(cell - step) = VARS(Vars_Set13, e)->cellValue74;
}

int cellcheck(Entity *e) {
    s8 step = *(const s16 *)((const u8 *)cellDeltaTable + (e->animationState & ~1));
    u16 expected = *(const u16 *)((const u8 *)set13_cellValueTable + (e->animationState & ~1));
    u16 *cell = VARS(Vars_Set13, e)->cellPtr + step;

    if (expected != *cell) {
        return 1;
    }
    cell -= step;
    if (expected != *cell) {
        return 1;
    }
    cell -= step;
    return expected != *cell;
}
