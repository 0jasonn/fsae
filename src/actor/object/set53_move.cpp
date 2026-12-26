#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set53_move3.h"

// set53_move (0x02070850): the rowing boat waits for players to board one of its two seats.
void set53_move(Entity *e) {
    u8 i;
    Vars_Set53Hull *v;
    u8 *grab;
    v = VARS(Vars_Set53Hull, e);
    PlayerData *player = playerWork;
    grab = v->grabTimer;
    for (i = 0; i < 4 && player->entity != NULL; i++, player++, grab++) {
        u16 a;
        u8 *flag;
        Entity **slot;
        u16 b;
        if ((player->jumpStatus & 0x80) || (player->statusFlags & 0x1000)) {
            continue;
        }
        if (func_02085e08(e, player->entity) == 0) {
            continue;
        }
        if (player->shieldStatus != 0) {
            continue;
        }
        func_0208919c(player->entity);
        if ((0x40 & player->actionFlags) || (player->statusFlags & 0x80)) {
            continue;
        }
        u16 state = e->animationState;
        Entity *pe = player->entity;
        if (state & 0xfb) {
            a = e->x.HALF.HI;
            b = pe->x.HALF.HI;
        } else {
            a = pe->y.HALF.HI;
            b = e->y.HALF.HI;
        }
        if (state >= 4) {
            u16 t = a;
            a = b;
            b = t;
        }
        if (a < b) {
            flag = &e->timer;
            slot = &VARS(Vars_Set53Seat, e->child)->rider0;
        } else {
            flag = &e->subtimer;
            slot = &VARS(Vars_Set53Seat, e->child)->rider1;
        }
        if (*flag == 0xff && (pe->animationState >> 1) == (player->inputDirection >> 3)) {
            if (++*grab > 10) {
                player->jumpStatus = 0x81;
                player->entity->zVelocity = 0x18000;
                player->entity->direction = 0xff;
                *grab = 0;
                *slot = player->entity;
                *flag = player->entity->type;
                player->statusFlags &= 0xfffb;
                player->statusFlags |= 0x1000;
                if (e->type2 != 0) {
                    player->holdObject = e->parent;
                } else {
                    player->holdObject = e;
                }
            }
            break;
        }
        *grab = 0;
    }
    if (e->animIndex != e->animationState) {
        InitAnimationForceUpdate(e, e->animationState);
    }
    set53_nop(e);
}
