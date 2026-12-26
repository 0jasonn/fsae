#include "engine/functions.h"
#include "global.h"
#include "engine/irq.h"

extern s16 data_02115c78[];            // shared with door_silver_init, [type][3] flat
#include "engine/effect_state.h"

// lever, 0x020699a4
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
        pos = data_02115c78 + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
        InitAnimationForceUpdate(e, 2);
    }
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// abutton, 0x02069a38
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
        pos = data_02115c78 + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
        InitAnimationForceUpdate(e, 0);
    }
    UpdateAnimationSingleFrame(e);
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// pwait, 0x02069ae4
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
        pos = data_02115c78 + e->type * 3;
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = pos[1];
    }
    e->spriteSettings.draw = (frameState.frameCount & 0x10) ? 2 : 0;
    if (effectState.progress >= 1) {
        PutObjWork(e);
    }
}

// breturn, 0x02069bac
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
