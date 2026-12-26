#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set11.h"
#include "engine/player.h"

// Set11 actor (module set11). Address -> name:
//   0x020635bc Set11 (original name)
//   0x020635d8 set11_init
//   0x02063678 set11_move
//   0x020637c8 set11_break (original name)

void Set11(Entity *e) {
    data_020d9f70[e->action](e);
}

// set11_init, 0x020635d8: shows the actor, sets its hitbox and status, starts the first action, resets the
// affine scale to 1.0 and updates the cell below it.
void set11_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->statusFlags = 0xd8;
    *(u8 *)&e->attackKnockback = 0xf4;
    e->hurtType = 0x35;
    e->hitType = 0xd;
    e->hitbox = data_020d9f66;
    e->collisionMask = 0x7ff;
    e->action++;
    AllocAffineSlot(e);
    InitAnimationForceUpdate(e, 0);
    scrollArgs[0] = 0x100;
    scrollArgs[1] = 0x100;
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    AddCheckSlot(e);
}

extern const s16 set11_scaleTable[];     // (x, y) pairs indexed by subtimer, was set11_scaleTable

void set11_move(Entity *e) {
    Entity *other;
    u8 index;

    if (e->contactFlags & 0x80) {
        if (!(e->statusFlags & 0x80)) {
            e->action++;
            e->drawFlags.sortPriority = 3;
            FreeAffineSlot(e);
            InitAnimationForceUpdate(e, 1);
            EnqueueSFX(0x56);
            return;
        }
        other = e->contactedEntity;
        if (other != NULL && other->objKind == 1) {
            PlayerData *player = &playerWork[other->type];
            if (player->paletteBits.bind != 0 && playerWork[other->type].magnetFlags == 0) {
                goto timer_step;
            }
        }
        EnqueueSFX(0x5b);
        e->timer = 0x40;
    }

timer_step:
    if (e->timer == 0) {
        return;
    }
    e->timer = e->timer - 1;
    e->subtimer = e->subtimer + 1;
    if (e->timer != 0) {
        index = e->subtimer & 0xe;
        scrollArgs[0] = set11_scaleTable[index];
        scrollArgs[1] = set11_scaleTable[index + 1];
        scrollArgs[2] = 0;
        ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    } else {
        scrollArgs[0] = 0x100;
        scrollArgs[1] = 0x100;
        scrollArgs[2] = 0;
        ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    }
}

void set11_break(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        RemoveCheckSlot(e);
        PutObjWork(e);
    }
}
