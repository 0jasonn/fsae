#include "engine/functions.h"
#include "global.h"
#include "actor/object/set3d.h"
#include "engine/player.h"

// Set3d actor, second unit (module set3d). Address -> name:
//   0x0205d0a0 set3d_initwait
//   0x0205d0ec set3d_stalk

void set3d_initwait(Entity *e) {
    Vars_Set3d *vars = VARS(Vars_Set3d, e);

    if (e->z.HALF.HI == -0x20) {
        TelopRequest(0x44d);
        vars->waitCount = 0xa8c;
        e->action = 4;
    } else {
        e->z.WORD -= 0x8000;
    }
    settail(e);
}

// set3d_stalk, 0x0205d0ec: type 0 is the body that follows its player (turned towards the player; when it touches the
// player it takes over the player's layer and state, and holds him); any other type is the flickering trail that
// vanishes after five blinks.
void set3d_stalk(Entity *e) {
    Vars_Set3d *vars = VARS(Vars_Set3d, e);

    if (e->type != 0) {
        if (e->x.WORD != 0 || e->y.WORD != 0) {
            e->spriteSettings.b0 ^= 1;
        }
        if (e->timer++ > 1) {
            e->timer = 0;
            e->unk_21++;
            if (e->unk_21 == 5) {
                PutObjWork(e);
            }
        }
        return;
    }
    settail(e);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (playerWork[e->type2].paletteBits.partner) {
            e->type2 ^= 1;
        }
    }
    e->direction = func_02086078(e, playerWork[e->type2].entity);
    MoveDir(e);
    if (func_02085a88(e, playerWork[e->type2].entity, 8, 8) == 0) {
        return;
    }
    e->action++;
    e->speed = 0x180;
    vars->timer64 = 2;
    vars->stalkTimer = 0x5a;
    e->unk_5c = playerWork[e->type2].entity->unk_5c & 0x55;
    e->statusFlags = 0x99;
    e->layer = playerWork[e->type2].entity->layer;
    if (playerWork[e->type2].entity->action == 1) {
        if (playerWork[e->type2].unk_26 == 0 && !(playerWork[e->type2].statusFlags & 0x10) &&
            playerWork[e->type2].entity->z.WORD == 0) {
            playerWork[e->type2].state = 0xe;
            playerWork[e->type2].stateTimer = 0xae;
            playerWork[e->type2].unk_39 = 0;
            playerWork[e->type2].unk_3a = 0x78;
        }
        playerWork[e->type2].entity->iframes = 0x7f;
    }
    SoundReq(0x28);
}
