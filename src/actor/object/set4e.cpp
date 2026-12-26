#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/map_state.h"

// Set4e actor (module set4e). Address -> name:
//   0x0205e620 Set4e (state table set4e_states, indexed by e->action)
//   0x0205e63c set4e_init (name from symbols.txt)
//   0x0205e714 set4e_move (original name)
//   0x0205e758 kanaamiRew (original name)

extern const EntityFunc set4e_states[]; // state table indexed by e->action

void Set4e(Entity *e) {
    set4e_states[e->action](e);
}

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

void kanaamiRew(Entity *e, u16 index); // 0x0205e758, not yet in functions.h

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

void kanaamiRew(Entity *e, u16 index) {
    RewCell(index, KANAAMI_CELL(-0x10, -0x10), 0x8000);
    RewCell((u16)(index + 1), KANAAMI_CELL(0, -0x10), 0x8000);
    RewCell((u16)(index + 2), KANAAMI_CELL(-0x10, 0), 0x8000);
    RewCell((u16)(index + 3), KANAAMI_CELL(0, 0), 0x8000);
}
