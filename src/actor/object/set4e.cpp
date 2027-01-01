#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/map_state.h"

// Actor set4e: plays the animation of a 2 by 2 block of wire net cells (kanaami), writing other cells while it runs.

void set4e_init(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step.
static u8 set4e_anim[] = {
    0, 1, 0, 0, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 2, 3, 0, 0, 1, 3, 0, 0,
    0, 1, 0, 0, 0, 1, 0, 1, 1, 3, 0, 0, 2, 3, 0, 0, 3, 3, 0, 0, 2, 3, 0, 0,
    1, 3, 0, 0, 0, 1, 0, 1, 0, 255, 0, 0x80,
};
u8 *set4e_anims[] = {set4e_anim};

static EntityFunc set4e_states[] = {set4e_init, set4e_move}; // indexed by e->action

// Runs the handler of the current action.
void Set4e(Entity *e) {
    set4e_states[e->action](e);
}

// Finds which of the four net cells it was placed on (else removes itself), moves to the middle of the block, writes
// the cells 0xd1 and on, and starts the animation.
void set4e_init(Entity *e) {
    e->layer = 0x8000;
    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 1;
    e->action = e->action + 1;

    switch (GetCellKindAtEntity(e)) {
    case 0xcd:
        e->x.HALF.HI += 0x10;
        e->y.HALF.HI += 0x10;
        break;
    case 0xce:
        e->y.HALF.HI += 0x10;
        break;
    case 0xcf:
        e->x.HALF.HI += 0x10;
        break;
    case 0xd0:
        break;
    default:
        PutObjWork(e);
        return;
    }
    e->x.HALF.HI = e->x.HALF.HI & ~0xf;
    e->y.HALF.HI = e->y.HALF.HI & ~0xf;
    InitAnimationForceUpdate(e, 0);
    kanaamiRew(e, 0xd1);
    set4e_move(e);
}

void kanaamiRew(Entity *e, u16 index);

// Animates, with a sound on marked frames; at the end writes the net cells 0xcd and on back and removes itself.
void set4e_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        kanaamiRew(e, 0xcd);
        PutObjWork(e);
        return;
    }
    if (e->frame & 1) {
        EnqueueSFX(0x91);
    }
}

#define KANAAMI_CELL(dx, dy)                                                                              \
    ((u16)(((e->x.HALF.HI + (dx) - mapState.originX) >> 4) | (((e->y.HALF.HI + (dy) - mapState.originY) >> 4) << 6)))

// Writes the four cells of the net (index to index + 3) around the actor on layer 0x8000.
void kanaamiRew(Entity *e, u16 index) {
    RewCell(index, KANAAMI_CELL(-0x10, -0x10), 0x8000);
    RewCell((u16)(index + 1), KANAAMI_CELL(0, -0x10), 0x8000);
    RewCell((u16)(index + 2), KANAAMI_CELL(-0x10, 0), 0x8000);
    RewCell((u16)(index + 3), KANAAMI_CELL(0, 0), 0x8000);
}
