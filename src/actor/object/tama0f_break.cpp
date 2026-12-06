// tama0f_break (0x0207dc3c). Needs #pragma opt_loop_invariants off (found by bf.py; fixes the register roles of the loop constants).
#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/tama0f.h"

extern const u8 data_020dcb10[];
extern const u8 data_020dcb13[];
extern const u8 data_020dcb17[];
extern const u16 data_020dcb28[];

#pragma opt_loop_invariants off
void tama0f_break(Entity *e) {
    u8 i = 0;
    u8 pick;
    e->subtimer = 0;
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x2000)) {
        func_020852ec(e);
        return;
    }
    if (e->health != 0) {
        if (e->parent->action < 4) {
            e->statusFlags = 0;
            e->health = 0;
            InitAnimationForceUpdate(e, 10);
            return;
        }
        for (i = 0; i < gameState.playerCount; i++) {
            PlayerData *p = &playerWork[i];
            if (p->unk_03 != 0 && func_02085764(p->entity, e, 0xb, 0xa)) {
                e->direction = (p->entity->animationState & 6) << 2;
                e->speed = p->entity->speed;
                e->subtimer = e->subtimer | (u8)(1 << (p->entity->animationState >> 1));
                func_020852ec(e);
            }
        }
        i = 0;
        if (e->subtimer == 0) {
            return;
        }
        if ((e->subtimer & 0xa) == 0xa) {
            e->health = 0;
            pick = func_02085620((u32)data_020dcb13);
        } else if ((e->subtimer & 5) == 5) {
            e->health = 0;
            pick = func_02085620((u32)data_020dcb13);
        } else {
            for (i = 0; i < 4; i++) {
                if ((e->subtimer & (1 << i)) && (e->wallFlags & data_020dcb28[i])) {
                    e->health = 0;
                    pick = func_02085620((u32)data_020dcb10);
                }
            }
        }
        if (e->health != 0) {
            return;
        }
        e->statusFlags = 0;
        tama0f_ruppyset(e, data_020dcb17[pick]);
        InitAnimationForceUpdate(e, 10);
        EnqueueSFX(0xac);
    } else if (e->unk_23 == 10) {
        if ((e->frame & 0x80) != 0) {
            PutObjWork(e);
        }
    } else {
        e->statusFlags = 0;
        InitAnimationForceUpdate(e, 10);
        EnqueueSFX(0xac);
    }
}
