#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/setdisp.h"
#include "engine/frame_counter.h"

// tame.cpp: 0x020701b8 .. 0x02070598, 3 functions. Address -> name:
//   0x020701b8 tame_dispatch, 0x020701d4 tame_init, 0x020702c8 tame_move

// Tame actor (module tame). Address -> name:
//   0x020701b8 tame_dispatch (provisional, runs the action table of the actor)
//   0x020701d4 tame_init, 0x020702c8 tame_move (original names)

typedef struct Vars_Tame {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 moveStep;
    /* 66 */ u8 unk_66[4];
    /* 6a */ u16 effectCounter;
} Vars_Tame;

extern const EntityFunc tame_actions[]; // indexed by e->action
void tame_move(Entity *e);

void tame_dispatch(Entity *e) {
    tame_actions[e->action](e);
}

void tame_init(Entity *e) {
    Entity *tmpl;

    tmpl = playerWork[e->type].entity;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = tmpl->spriteSettings.oamPriority;
    e->action++;
    e->animationState = tmpl->animationState >> 1;
    e->direction = ((e->animationState + 1) & 3) << 3;
    e->subtimer = 6;
    VARS(Vars_Tame, e)->moveStep = 0;
    VARS(Vars_Tame, e)->effectCounter = 0;
    e->speed = 0x140;
    e->tileLo = 0x3c;
    e->spriteSettings.tileHi = 3;
    e->spriteSettings.palette = 6;
    e->spriteIndex = 0x2a;
    InitAnimationForceUpdate(e, 7);
    if (e->type2 != 0) {
        e->timer = 0x46;
        return;
    }
    e->spriteSettings.draw = 1;
    e->timer = 0x28;
    tame_move(e);
}

// Tame actor (module tame). Address -> name (original names from symbols.txt):
//   0x020702c8 tame_move

// Fields of the tame actor beyond the common part of Entity
typedef struct Vars_TameMove {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 moveStep; // offset applied to the position each frame (read as s16 below)
    /* 66 */ u8 unk_66[4];
    /* 6a */ u16 effectCounter; // counts the effects spawned at the end of the timer
} Vars_TameMove;

extern const s8 tame_offsetsType0[];
extern const s8 tame_offsetsType1[];

// tame_move, 0x020702c8. Follows the player slot of e->type (stride 0x94): copies its height and its sprite layer,
// then offsets the position from the player by the animation table and runs the timer effects.
void tame_move(Entity *e) {
    Entity *target;
    const s8 *offsets;
    u8 kind;
    s32 step;
    Entity *effect;

    target = playerWork[e->type].entity;
    if (playerWork[e->type].attackStatus == 0) {
        PutObjWork(e);
        return;
    }
    e->z.HALF.HI = target->z.HALF.HI;
    if (e->type2 != 0) {
        if (playerWork[e->type].tameState >= 0x14) {
            e->spriteSettings.draw = 1;
            offsets = tame_offsetsType1;
            kind = playerWork[e->type].tameState;
        } else {
            if (playerWork[e->type].tameState != 0) {
                e->spriteSettings.draw = 0;
                return;
            }
            PutObjWork(e);
            return;
        }
    } else {
        if ((playerWork[e->type].actionFlags & 1) != 0) {
            offsets = tame_offsetsType0;
            kind = playerWork[e->type].actionFlags;
        } else {
            PutObjWork(e);
            return;
        }
    }
    if (kind != 0) {
        UpdateAnimationSingleFrame(e);
        if (e->timer != 0) {
            e->timer--;
            if (e->type2 != 0) {
                step = (0x46 - e->timer) * 10;
                VARS(Vars_TameMove, e)->moveStep = step / 70;
            } else {
                if ((e->timer & 3) == 0) {
                    VARS(Vars_TameMove, e)->moveStep++;
                }
            }
        } else {
            if (e->type2 != 0) {
                VARS(Vars_TameMove, e)->moveStep = 10;
            }
            if (VARS(Vars_TameMove, e)->effectCounter != 0) {
                if ((frameCounter.frame & 0x1f) == 0) {
                    effect = EffectSet(e, 7, 0);
                    if (effect != 0) {
                        effect->layer = e->layer;
                    }
                }
            } else {
                EnqueueSFX(0x1b);
                effect = EffectSet(e, 0x12, 0);
                if (effect != 0) {
                    effect->layer = e->layer;
                }
                VARS(Vars_TameMove, e)->effectCounter++;
            }
        }
        e->spriteSettings.drawList = target->spriteSettings.drawList;
        e->x.HALF.HI = target->x.HALF.HI + offsets[e->animationState * 2];
        e->y.HALF.HI = target->y.HALF.HI + offsets[e->animationState * 2 + 1];
        e->layer = target->layer;
        switch (e->animationState) {
        case 0:
            e->y.HALF.HI = e->y.HALF.HI - (s16)VARS(Vars_TameMove, e)->moveStep;
            break;
        case 1:
            e->x.HALF.HI = e->x.HALF.HI + (s16)VARS(Vars_TameMove, e)->moveStep;
            break;
        case 2:
            e->y.HALF.HI = e->y.HALF.HI + (s16)VARS(Vars_TameMove, e)->moveStep;
            break;
        case 3:
            e->x.HALF.HI = e->x.HALF.HI - (s16)VARS(Vars_TameMove, e)->moveStep;
            break;
        }
        if (e->subtimer-- == 0) {
            e->subtimer = 6;
            e->direction = e->direction ^ 0x10;
        }
        MoveDir(e);
        if (e->type2 == 0) {
            if ((playerWork[e->type].actionFlags & 0x40) != 0) {
                e->action++;
            }
        }
    } else {
        PutObjWork(e);
    }
}
