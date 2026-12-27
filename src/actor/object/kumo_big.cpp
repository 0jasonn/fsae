#include "engine/functions.h"
#include "global.h"
#include "actor/object/kumo_big.h"

// Big clouds of the stage select screen (module kumo_big; kumo = cloud): one drifts off to the left, one to the right.

// Left cloud: runs the handler of the current action.
void kumo_big0(Entity *e) {
    kumoBig0Table[e->action](e);
}

// Places the cloud by type (set_pos) with a delay of 0x1e frames; also the init of the right cloud.
void kumo_big0_init(Entity *e) {
    u8 nextAction = e->action + 1;

    e->action = nextAction;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0x1e;
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// After the delay moves 2 pixels a frame to the left and is removed past x -0x78.
void kumo_big0_move(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    e->x.HALF.HI -= 2;
    if (e->x.HALF.HI > -0x78) {
        return;
    }
    PutObjWork(e);
}

// Right cloud: runs the handler of the current action.
void kumo_big1(Entity *e) {
    kumoBig1Table[e->action](e);
}

// After the delay moves 2 pixels a frame to the right and is removed at x 0x198.
void kumo_big1_move(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    e->x.HALF.HI += 2;
    if (e->x.HALF.HI < 0x198) {
        return;
    }
    PutObjWork(e);
}
