#include "engine/functions.h"
#include "global.h"
#include "engine/irq.h"
#include "actor/object/key.h"

#include "engine/effect_state.h"

// Shows animation 2 at the position of its type until effectState.progress reaches 1.
void lever(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->spriteSettings.palette = 5;
        pos = key_initTable + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
        InitAnimationForceUpdate(e, 2);
    }
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// Shows sprite 0x6b at the position of its type until effectState.progress reaches 1.
void abutton(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteIndex = 0x6b;
        e->tileLo = 0x40;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->spriteSettings.tileHi = 2;
        e->spriteSettings.palette = 5;
        pos = key_initTable + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
        InitAnimationForceUpdate(e, 0);
    }
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// Blinks sprite 0x4e (16 frames on, 16 off) at the position of its type until effectState.progress reaches 1.
void pwait(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    s16 *pos;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->drawFlags.sortPriority = 3;
        e->spriteIndex = 0x4e;
        e->tileLo = 0x80;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.tileHi = 3;
        e->spriteSettings.palette = 1;
        pos = key_initTable + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
    }
    e->spriteSettings.draw = (frameState.frameCount & 0x10) ? 2 : 0;
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// Shows sprite 0xb2 at (8, 0xa0) until effectState.progress reaches 1.
void breturn(Entity *e) {
    u8 action = e->action;
    u8 nextAction;
    if (action == 0) {
        nextAction = action + 1;
        e->action = nextAction;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.draw = 2;
        e->x.HALF.HI = 8;
        e->y.HALF.HI = 0xa0;
    }
    e->spriteIndex = 0xb2;
    e->spriteSettings.palette = 8;
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}
