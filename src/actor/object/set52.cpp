#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/setdisp.h"
#include "engine/frame_counter.h"

// Set actor 0x52: the effect of a player charging an attack (tame = charging). tame_dispatch runs tame_init and
// tame_move while the player charges, then the set52 functions of the marker that follows the player.

// Fields of the tame actor beyond the common part of Entity
typedef struct Vars_Tame {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u16 moveStep; // offset applied to the position each frame (read as s16 below)
    /* 66 */ u8 unk_66[4];
    /* 6a */ u16 effectCounter; // counts the effects spawned at the end of the timer
} Vars_Tame;

void tame_move(Entity *e);

void tame_init(Entity *e);
void set52_init(Entity *e);
void set52_move(Entity *e);
void set52_end(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set52_anim10[] = {48, 2, 0, 0, 49, 2, 0, 0, 50, 2, 0, 0, 50, 2, 0, 0x80};
static const u8 set52_anim11[] = {65, 2, 0, 0, 66, 2, 0, 0, 67, 2, 0, 0, 67, 2, 0, 0x80};
static const u8 set52_anim12[] = {
    75, 1, 3, 0, 74, 1, 3, 0, 73, 1, 3, 0, 72, 1, 3, 0, 71, 1, 3, 0, 70, 1, 3, 0,
    69, 1, 3, 0, 68, 1, 3, 0x80, 0x20, 0,
};
static const u8 set52_anim13[] = {
    75, 1, 2, 0, 74, 1, 2, 0, 73, 1, 2, 0, 72, 1, 2, 0, 71, 1, 2, 0, 70, 1, 2, 0,
    69, 1, 2, 0, 68, 1, 2, 0x80, 0x20, 0,
};
static const u8 set52_anim0[] = {
    255, 2, 0, 0, 0, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0, 4, 2, 0, 0,
    5, 2, 0, 0, 6, 2, 0, 0, 7, 2, 0, 0, 8, 2, 0, 0, 9, 2, 0, 0, 10, 2, 0, 0,
    11, 2, 0, 0, 12, 2, 0, 0, 13, 255, 0, 0x80,
};
static const u8 set52_anim4[] = {
    255, 2, 0, 0, 0, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0, 4, 2, 0, 0,
    5, 2, 0, 0, 6, 2, 0, 0, 7, 2, 0, 0, 8, 2, 0, 0, 9, 2, 0, 0, 10, 2, 0, 0,
    11, 2, 0, 0, 12, 2, 0, 0, 13, 2, 0, 0x80, 0x20, 0,
};
static const u8 set52_anim5[] = {
    255, 2, 0, 0, 17, 2, 0, 0, 18, 2, 0, 0, 19, 2, 0, 0, 20, 2, 0, 0, 21, 2, 0, 0,
    22, 2, 0, 0, 23, 2, 0, 0, 24, 2, 0, 0, 25, 2, 0, 0, 26, 2, 0, 0, 27, 2, 0, 0,
    28, 2, 0, 0, 29, 2, 0, 0, 30, 2, 0, 0x80, 0x20, 0,
};
static const u8 set52_anim6[] = {
    255, 2, 0, 0, 34, 2, 0, 0, 35, 2, 0, 0, 36, 2, 0, 0, 37, 2, 0, 0, 38, 2, 0, 0,
    39, 2, 0, 0, 40, 2, 0, 0, 41, 2, 0, 0, 42, 2, 0, 0, 43, 2, 0, 0, 44, 2, 0, 0,
    45, 2, 0, 0, 46, 2, 0, 0, 47, 2, 0, 0x80, 0x20, 0,
};
static const u8 set52_anim7[] = {
    255, 2, 0, 0, 51, 2, 0, 0, 52, 2, 0, 0, 53, 2, 0, 0, 54, 2, 0, 0, 55, 2, 0, 0,
    56, 2, 0, 0, 57, 2, 0, 0, 58, 2, 0, 0, 59, 2, 0, 0, 60, 2, 0, 0, 61, 2, 0, 0,
    62, 2, 0, 0, 63, 2, 0, 0, 64, 2, 0, 0x80, 0x20, 0,
};
static const u8 set52_anim8[] = {14, 2, 0, 0, 15, 2, 0, 0, 16, 2, 0, 0, 16, 2, 0, 0x80};
static const u8 set52_anim9[] = {31, 2, 0, 0, 32, 2, 0, 0, 33, 2, 0, 0, 33, 2, 0, 0x80};
static const u8 set52_anim1[] = {
    255, 2, 0, 0, 17, 2, 0, 0, 18, 2, 0, 0, 19, 2, 0, 0, 20, 2, 0, 0, 21, 2, 0, 0,
    22, 2, 0, 0, 23, 2, 0, 0, 24, 2, 0, 0, 25, 2, 0, 0, 26, 2, 0, 0, 27, 2, 0, 0,
    28, 2, 0, 0, 29, 2, 0, 0, 30, 255, 0, 0x80,
};
static const u8 set52_anim2[] = {
    255, 2, 0, 0, 34, 2, 0, 0, 35, 2, 0, 0, 36, 2, 0, 0, 37, 2, 0, 0, 38, 2, 0, 0,
    39, 2, 0, 0, 40, 2, 0, 0, 41, 2, 0, 0, 42, 2, 0, 0, 43, 2, 0, 0, 44, 2, 0, 0,
    45, 2, 0, 0, 46, 2, 0, 0, 47, 255, 0, 0x80,
};
static const u8 set52_anim3[] = {
    255, 2, 0, 0, 51, 2, 0, 0, 52, 2, 0, 0, 53, 2, 0, 0, 54, 2, 0, 0, 55, 2, 0, 0,
    56, 2, 0, 0, 57, 2, 0, 0, 58, 2, 0, 0, 59, 2, 0, 0, 60, 2, 0, 0, 61, 2, 0, 0,
    62, 2, 0, 0, 63, 2, 0, 0, 64, 255, 0, 0x80,
};
extern const u8 *const set52_anims[] = {
    set52_anim0, set52_anim1, set52_anim2, set52_anim3, set52_anim4, set52_anim5, set52_anim6, set52_anim7,
    set52_anim8, set52_anim9, set52_anim10, set52_anim11, set52_anim12, set52_anim13, set52_anim12, set52_anim12,
};

static const s8 tame_offsetsType1[] = {-1, -11, 4, -1, 4, 2, -4, -1};
static const s8 tame_offsetsType0[] = {-1, -11, 8, -1, 4, 7, -8, -1};
static EntityFunc tame_actions[] = {tame_init, tame_move, set52_init, set52_move, set52_end}; // indexed by e->action

// Runs the handler of the current action. (Provisional name.)
void tame_dispatch(Entity *e) {
    tame_actions[e->action](e);
}

// Takes the direction of the player and sets up the effect. With type2 0 it shows at once and takes its first step;
// otherwise it starts hidden with a longer timer.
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
                VARS(Vars_Tame, e)->moveStep = step / 70;
            } else {
                if ((e->timer & 3) == 0) {
                    VARS(Vars_Tame, e)->moveStep++;
                }
            }
        } else {
            if (e->type2 != 0) {
                VARS(Vars_Tame, e)->moveStep = 10;
            }
            if (VARS(Vars_Tame, e)->effectCounter != 0) {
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
                VARS(Vars_Tame, e)->effectCounter++;
            }
        }
        e->spriteSettings.drawList = target->spriteSettings.drawList;
        e->x.HALF.HI = target->x.HALF.HI + offsets[e->animationState * 2];
        e->y.HALF.HI = target->y.HALF.HI + offsets[e->animationState * 2 + 1];
        e->layer = target->layer;
        switch (e->animationState) {
        case 0:
            e->y.HALF.HI = e->y.HALF.HI - (s16)VARS(Vars_Tame, e)->moveStep;
            break;
        case 1:
            e->x.HALF.HI = e->x.HALF.HI + (s16)VARS(Vars_Tame, e)->moveStep;
            break;
        case 2:
            e->y.HALF.HI = e->y.HALF.HI + (s16)VARS(Vars_Tame, e)->moveStep;
            break;
        case 3:
            e->x.HALF.HI = e->x.HALF.HI - (s16)VARS(Vars_Tame, e)->moveStep;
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

// set52_init, 0x02070598: the marker that follows a player: takes the player's facing and starts the animation of that
// facing, offset by 4 while the player's action flags have bit 0x10 set.
void set52_init(Entity *e) {
    Entity *player;

    player = playerWork[e->type].entity;
    e->spriteSettings.draw = 1;
    e->action++;
    CopyPosition(e, player);
    e->animationState = player->animationState;
    e->spriteIndex = 0x7f;
    e->spriteSettings.tileHi = 3;
    e->tileLo = 0;
    e->spriteSettings.palette = 1;
    if (playerWork[e->type].actionFlags & 0x10) {
        InitAnimationForceUpdate(e, (e->animationState >> 1) + 4);
    } else {
        InitAnimationForceUpdate(e, e->animationState >> 1);
    }
}

// Follows the player and flashes while their actionFlags are set; once they clear, starts the end animation if the
// current one has finished, else removes itself.
void set52_move(Entity *e) {
    Entity *tmpl;

    tmpl = playerWork[e->type].entity;
    CopyPosition(e, tmpl);
    UpdateAnimationSingleFrame(e);
    if (playerWork[e->type].actionFlags != 0) {
        if ((frameCounter.frame & 3) != 0) {
            return;
        }
        e->spriteSettings.palette ^= 7;
        return;
    }
    if (e->frame & 0x80) {
        e->action++;
        InitAnimationForceUpdate(e, (e->animationState >> 1) + 8);
        return;
    }
    PutObjWork(e);
}

// Plays the end animation and removes itself.
void set52_end(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}
