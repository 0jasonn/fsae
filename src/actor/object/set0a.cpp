#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"
#include "actor/object/set0a.h"
#include "game/savemedia.h"

// Set0a actor (module set0a). Address -> name:
//   0x02057c64 Set0a
//   0x02057ca8 set0a_init (original name)
//   0x02057ccc set0a_wait (original name)
//   0x02057cec set0a_move
//   0x02057d58 set0a_moveset
//   0x02057dec set0a_setenemy

extern const EntityFunc set0a_actions[];
extern u8 encntSharedState;

void Set0a(Entity *e) {
    if (VARS(SetVars, e)->retainFlag != 0 && encntSharedState == 0) {
        PutObjWork(e);
        return;
    }
    set0a_actions[e->action](e);
}

void set0a_init(Entity *e) {
    e->action++;
    if (e->subtimer != 0) {
        return;
    }
    set0a_moveset(e);
}

void set0a_wait(Entity *e) {
    e->subtimer--;
    if (e->subtimer != 0) {
        return;
    }
    set0a_moveset(e);
}

extern const u8 set0a_kindBits[];

void set0a_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        set0a_setenemy(e);
        return;
    }
    if (e->frame & 0x80) {
        PutObjWork(e);
        return;
    }
    if ((e->frame & 0x40) == 0) {
        return;
    }
    e->frame = 0;
    if (e->subtimer == 0) {
        EnqueueSFX(0x74);
    } else {
        EnqueueSFX(0x9d);
    }
}

void set0a_moveset(Entity *e) {
    e->action = 2;
    if (VARS(SetVars, e)->setKind != 0x12) {
        if (e->x.HALF.HI != 0 || e->y.HALF.HI != 0) {
            e->spriteSettings.draw = 1;
        }
    }
    if (ReadBit(set0a_kindBits, VARS(SetVars, e)->setKind)) {
        e->subtimer = 1;
        e->tileLo = 0xf4;
        e->spriteSettings.palette = 1;
        e->spriteSettings.tileHi = 2;
        e->spriteIndex = 0x91;
    }
    InitAnimationForceUpdate(e, 0);
}

void set0a_setenemy(Entity *e) {
    Entity *child = GetObjWork();

    if (child == 0) {
        return;
    }
    child->objKind = 3;
    child->objId = VARS(SetVars, e)->setKind;
    child->type = VARS(SetVars, e)->setParam1;
    child->type2 = VARS(SetVars, e)->setParam2;
    child->timer = e->timer;
    EmPalamCopy(e, child);
    RegistObjWork(4, child);
    e->frame = 0;
}
