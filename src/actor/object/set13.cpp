#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set13_cell.h"
#include "actor/object/set13.h"

// Turning bar (module set13), set object 0x13: three map cells in a line that turn in steps of a quarter turn.

void set13_wait(Entity *e);
void set13_move0(Entity *e);
void set13_move1(Entity *e);

static const EntityFunc set13_stateTable[] = {set13_init, set13_wait, set13_move0, set13_move1}; // indexed by e->action
static const u16 set13_cellValueTable[] = {0x4016, 0x4017}; // expected cell value, indexed by animationState / 2

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set13_anim0[] = {0, 255, 0, 0x80};
static const u8 set13_anim1[] = {1, 255, 0, 0x80};
static const u8 set13_anim2[] = {2, 255, 0, 0x80};
static const u8 set13_anim3[] = {3, 255, 0, 0x80};
extern const u8 *const set13_anims[] = {set13_anim0, set13_anim1, set13_anim2, set13_anim3};

// Runs the handler of the current action.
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

// Waits for the type bits, then takes the old cells away and starts to turn (type2 1: does not check the bits again).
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

// After the turning picture of 8 frames writes the cells of the new position and waits timer frames.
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

// Pause between turns, held while the bar's cells are changed. type2 2 stops without the flags; type2 3 turns only when
// the flags change.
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

// Writes the three cells of the bar for the current position, saving what was on the two ends. (Originally writecell.)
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

// Puts the saved cells back on the two ends of the bar. (Originally rewritecell.)
void hidari_rewritecell(Entity *e) {
    s8 step = *(const s16 *)((const u8 *)cellDeltaTable + (e->animationState & ~1));
    u16 *cell = VARS(Vars_Set13, e)->cellPtr + step;
    *cell = VARS(Vars_Set13, e)->cellValue70;
    cell -= step;
    *(cell - step) = VARS(Vars_Set13, e)->cellValue74;
}

// Returns nonzero when one of the three cells no longer holds the bar.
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
