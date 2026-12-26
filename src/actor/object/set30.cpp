#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/rewhalf.h"
#include "actor/object/set30_2.h"
#include "game/frame_load.h"

// set30.cpp: 0x02068dd0 .. 0x020690a0, 4 functions. Address -> name:
//   0x02068dd0 Set30, 0x02068e18 set30_init, 0x02068f58 set30_wait, 0x02069030 set30_move

extern EntityFunc set30StateTable[];

// Set30 (0x02068dd0): counts the subtimer down and restarts the animation at zero, then runs the state function.
void Set30(Entity *e) {
    if (e->subtimer != 0) {
        e->subtimer--;
        if (e->subtimer == 0) {
            InitAnimationForceUpdate(e, e->animationState);
        }
    }
    set30StateTable[e->action](e);
}

// set30_init (0x02068e18): sets up the actor (type2 keeps its low two bits, bit 7 becomes typeFlag) and picks its
// vgroup from the per-stage table (set30_vgroupsByStage) or, from stage 5 on, from the current frame's roomNo (set30_vgroupsByRoom).
void set30_init(Entity *e) {
    if ((e->type2 & 0x7f) == 3) {
        e->type2 = (e->type2 & 0x80) | (gameState.playerCount - 2);
    }
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    e->hitbox = set30Hitbox;
    UpdateSpriteForCollisionLayer(e);
    InitAnimationForceUpdate(e, 0);
    VARS(Vars_Set30, e)->typeFlag = e->type2 >> 7;
    e->type2 = e->type2 & 3;
    e->spriteSettings.drawList = 2;
    if (gameState.active != 0) {
        GetVGroup(e, set30_vgroupsByStage[e->type2 + 0xc]);
        return;
    }
    if (gameState.stageNo >= 5) {
        const FRAME_INFO_ *frame = bgmIndexTable[gameState.stageNo][gameState.floorNo].frame;
        GetVGroup(e, set30_vgroupsByRoom[e->type2 + frame->roomNo * 3]);
    } else {
        GetVGroup(e, set30_vgroupsByStage[e->type2 + gameState.stageNo * 3]);
    }
}

// set30_wait (0x02068f58): compares the number of agreeing players (motiagecheck) with the animation state. When all
// are there (type2 + 2) the flag bit is set and the actor switches to action 2; otherwise the animation follows the
// count up or down.
void set30_wait(Entity *e) {
    u8 check = motiagecheck(e);
    if (check >= e->type2 + 2) {
        em12_typeMasks[e->areaIndex] |= flagBits[e->type];
        e->action = 2;
        e->subtimer = 0;
        e->z.HALF.HI = 0;
        e->animationState = 4;
        InitAnimationForceUpdate(e, 4);
        EnqueueSFX(0x71);
        return;
    }
    if (check > e->animationState) {
        if (e->type2 + 1 == check) {
            e->subtimer = 4;
            InitAnimationForceUpdate(e, check + 1);
        } else {
            InitAnimationForceUpdate(e, check);
        }
        EnqueueSFX(0x12);
    } else {
        if (check < e->animationState) {
            InitAnimationForceUpdate(e, check);
        }
    }
    e->animationState = check;
}

// set30_move (0x02069030): once typeFlag is set, starts the action when the agreeing count is still below type2 + 2.
void set30_move(Entity *e) {
    int state;
    if (VARS(Vars_Set30, e)->typeFlag == 0) {
        return;
    }
    state = motiagecheck(e);
    if (state >= 2 + e->type2) {
        return;
    }
    e->action = 1;
    e->animationState = state;
    em12_typeMasks[e->areaIndex] ^= flagBits[e->type];
    InitAnimationForceUpdate(e, e->animationState);
}
