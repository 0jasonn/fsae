#include "engine/functions.h"
#include "global.h"
#include "actor/object/heart_lift.h"

// Lever handle actor (module heart_lift, originally lift_move and lift_end): pulling the handle and the wait after it.
// The movement of the handle is in nemoto.cpp.

// While the player faces the handle's way (type) and animates, pulls the handle (nemoto_leverMove). On the first frame
// moves a player already facing that way one step into place when the cell is free.
void heart_lift_move(Entity *e) {
    Vars_HeartLift *v = VARS(Vars_HeartLift, e);
    Entity *player = playerWork[e->type2].entity;
    u16 x;
    u16 y;
    int blocked;

    if (v->phase == 0) {
        if (player->animationState == e->type * 2) {
            x = e->x.HALF.HI + heartLiftOffsetTable[player->animationState];
            y = e->y.HALF.HI + heartLiftOffsetTable[player->animationState + 1];
            blocked = GetCollisionDataAtWorldCoords(x, y, player->layer);
            if (blocked == 0 || (u8)(blocked - 0xf) >= 0x11) {
                player->x.HALF.HI = x;
                player->y.HALF.HI = y;
            }
        }
        v->phase = 1;
        e->subtimer = 2;
    }
    if ((player->animationState >> 1) != e->type) {
        return;
    }
    if (player->frame == 0) {
        return;
    }
    nemoto_leverMove(e);
    if (v->phase == 1) {
        v->phase = 2;
        EnqueueSFX(0xa4);
    }
}

// Keeps the handle registered for carrying while holdTimer runs, then goes back one action.
void heart_lift_end(Entity *e) {
    Vars_HeartLift *v = VARS(Vars_HeartLift, e);

    v->phase = 0;
    if (v->holdTimer == 0) {
        e->action--;
        return;
    }
    RegisterCarryEntity(e);
    v->holdTimer--;
}
