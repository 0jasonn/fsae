#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "game/frame_load.h"
#include "actor/object/set30.h"

// Actor set30: a switch that needs type2 + 2 players at once (counted by motiagecheck) to set the area mask bit of its
// type.

void set30_init(Entity *e);
void set30_wait(Entity *e);
void set30_move(Entity *e);

// Y offset of the players on the switch, indexed by the animation state
static const s8 set30_playerYOffsets[] = {-3, -2, -1, 0, 1};
static const EntityFunc set30StateTable[] = {set30_init, set30_wait, set30_move}; // indexed by action
// Vgroup ids per roomNo of the frame, three per type2
static const u16 set30_vgroupsByRoom[] = {
    85, 86, 87, 34, 35, 36, 105, 104, 103, 58, 59, 60, 61, 62, 63, 34, 35, 36, 34, 35, 36, 34, 35, 36, 34, 35, 36, 34,
    35, 36, 34, 35, 36, 34, 35, 36, 105, 104, 103, 58, 59, 60, 85, 86, 87,
};
static const u8 set30Hitbox[] = {0, 0xfc, 0, 0, 0, 0, 0xa, 8};

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set30_anim0[] = {0, 255, 0, 0x80};
static const u8 set30_anim1[] = {1, 255, 0, 0x80};
static const u8 set30_anim2[] = {2, 255, 0, 0x80};
static const u8 set30_anim3[] = {3, 255, 0, 0x80};
static const u8 set30_anim4[] = {4, 255, 0, 0x80};

// Vgroup ids per stage, three per type2
static const u16 set30_vgroupsByStage[] = {
    34, 35, 36, 58, 59, 60, 85, 86, 87, 105, 104, 103, 61, 62, 63, 34, 35, 36, 34, 35, 36,
};
extern const u8 *const set30_anims[] = {set30_anim0, set30_anim1, set30_anim2, set30_anim3, set30_anim4};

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
// vgroup from the per-stage table (set30_vgroupsByStage) or, from stage 5 on, from the current frame's roomNo
// (set30_vgroupsByRoom).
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

// One player's contribution to motiagecheck: a player whose bit is in the mask gets a table byte written, and
// counts up or down depending on its status flags and the child entity it is linked to.
#define MOTIA_CHECK_PLAYER(idx, bit)                                       \
    if (mask & (bit)) {                                                    \
        playerWork[idx].yOffset = set30_playerYOffsets[e->animationState]; \
        if (playerWork[idx].statusFlags & 0x90) {                          \
            count--;                                                       \
        } else {                                                           \
            Entity *ent = playerWork[idx].entity;                          \
            Entity *linked = *(Entity **)ent->unk_6c;                      \
            if (linked != NULL && linked->child->objKind == 1 &&           \
                !(mask & flagBits[linked->child->type])) {                 \
                count++;                                                   \
            }                                                              \
        }                                                                  \
    }

// motiagecheck (0x020690a0): counts the players and linked children that agree with the actor's animation state.
u8 motiagecheck(Entity *e) {
    s32 mask;
    u8 count;
    mask = GetTouchingPlayerMask(e);
    count = CountBits(mask);
    MOTIA_CHECK_PLAYER(0, 0x1)
    MOTIA_CHECK_PLAYER(1, 0x2)
    MOTIA_CHECK_PLAYER(2, 0x4)
    MOTIA_CHECK_PLAYER(3, 0x8)
    return count;
}
