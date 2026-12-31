#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "actor/enemy/em00.h"
#include "actor/enemy/em0b_init.h"
#include "game/bganm_api.h"

// Actor em0b: waits until a player is in line with it, slides at them and then slides back.

void em0b_wait(Entity *e);
void em0b_move(Entity *e);
void em0b_return(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 em0b_anim0[] = {0, 255, 0, 0};

extern const u8 em0b_hitbox[] = {0, 0, 9, 4, 4, 9, 4, 4}; // also used by em2b
extern const u8 *const em0b_anims[] = {em0b_anim0};

static const EntityFunc em0b_actions[] = {em0b_init, em0b_wait, em0b_move, em0b_return};
static const s16 em0b_dirSteps[] = {0, -1, 1, 0, 0, 1, -1, 0}; // x and y step for each direction / 8
static const s8 em0b_trapCheckOffsets[] = {4, -9, -4, -9, 9, 4, 9, -4, 4, 9, -4, 9, -9, 4, -9, 4};

// Main of em0b: the same check of the counter as Em0a, then the handler of the current action.
void Em0b(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    em0b_actions[e->action](e);
}

// Sets up picture and hitbox; types other than 0 slide at speed 0x400.
void em0b_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->hitbox = em0b_hitbox;
    VARS(Vars_Em0bInit, e)->counter78 = 0;
    e->action++;
    if (e->type != 0) {
        e->speed = 0x400;
    }
    InitAnimationForceUpdate(e, 0);
}

// Waits for a player in line (CheckPlayerInLine) with a free way ahead. Then stores in the word at 0x7c the coordinate
// where the slide turns around, timer * 8 units from here, and starts to slide.
void em0b_wait(Entity *e) {
    u32 input;

    input = CheckPlayerInLine(e, 10);
    if ((input & 0x80) == 0) {
        return;
    }
    e->direction = input & 0x18;
    if (trapAttBitCheck(e) != 0) {
        return;
    }
    switch (e->direction >> 3) {
    case 0:
        *(s16 *)((u8 *)e + 0x7c) = e->y.HALF.HI - (e->timer << 3);
        break;
    case 1:
        *(s16 *)((u8 *)e + 0x7c) = e->x.HALF.HI + (e->timer << 3);
        break;
    case 2:
        *(s16 *)((u8 *)e + 0x7c) = e->y.HALF.HI + (e->timer << 3);
        break;
    case 3:
        *(s16 *)((u8 *)e + 0x7c) = e->x.HALF.HI - (e->timer << 3);
        break;
    }
    u8 action;

    action = e->action;
    *(s32 *)((u8 *)e + 0x78) = 0;
    e->action = action + 1;
}

// em0b_move(OBJ_WORK_*), 0x0202c350: the slide of em0b. It turns around (next action, half speed, opposite direction,
// sound when it has already moved) when the cell one step ahead is reserved by a push block, when ProcessMovement0 fails,
// or, while the timer runs, when the position passes slideLimit in the slide direction. counter78 counts the frames
// moved, up to 0x3c.
void em0b_move(Entity *e) {
    s32 step;
    int index;
    BOOL turn;
    BOOL blocked;

    index = (e->direction >> 3) * 2;
    step = (s16)(e->speed >> 8);
    turn = FALSE;
    // the cell one step ahead (64 cells per row); "blocked = ... : turn" reuses the 0 of turn as in the ROM
    blocked = Check1BlockOshiYoyaku(((e->y.HALF.HI + step * em0b_dirSteps[index + 1]) >> 4) * 0x40 |
                                        ((e->x.HALF.HI + step * em0b_dirSteps[index]) >> 4),
                                    e->layer) != 0
                  ? TRUE
                  : turn;
    if (ProcessMovement0(e) == 0 || blocked) {
        turn = TRUE;
    } else if (e->timer != 0) {
        switch (e->direction >> 3) {
        case 0:
            if (e->y.HALF.HI < VARS(Vars_Em0bInit, e)->slideLimit) {
                turn = TRUE;
            }
            break;
        case 1:
            if (e->x.HALF.HI > VARS(Vars_Em0bInit, e)->slideLimit) {
                turn = TRUE;
            }
            break;
        case 2:
            if (e->y.HALF.HI > VARS(Vars_Em0bInit, e)->slideLimit) {
                turn = TRUE;
            }
            break;
        case 3:
            if (e->x.HALF.HI < VARS(Vars_Em0bInit, e)->slideLimit) {
                turn = TRUE;
            }
            break;
        }
    }
    if (turn) {
        e->action++;
        e->speed >>= 1;
        e->direction ^= 0x10;
        if (VARS(Vars_Em0bInit, e)->counter78 != 0) {
            SoundReq(0x1d);
        }
    }
    if (VARS(Vars_Em0bInit, e)->counter78 < 0x3c) {
        VARS(Vars_Em0bInit, e)->counter78++;
    }
}

// Slides back until it cannot move any further, then waits again (two actions back) with the speed doubled to its old
// value.
void em0b_return(Entity *e) {
    if (ProcessMovement0(e) != 0) {
        return;
    }
    e->action -= 2;
    e->speed = e->speed << 1;
}

// Tests the collision at the two points of em0b_trapCheckOffsets for the direction; returns 1 when one is solid, and
// then the slide does not start.
BOOL trapAttBitCheck(Entity *e) {
    u8 index;
    u16 px;
    u16 py;
    s32 result;

    index = (e->direction >> 1) & 0xff;
    px = (u16)(e->x.HALF.HI + em0b_trapCheckOffsets[index]);
    py = (u16)(e->y.HALF.HI + em0b_trapCheckOffsets[index + 1]);
    result = GetCollisionDataAtWorldCoords((s16)px, (s16)py, e->layer);
    if ((py & 8) == 0) {
        result = (u8)(result >> 2);
    }
    if ((px & 8) == 0) {
        result = (u8)(result >> 1);
    }
    if (result & 1) {
        return 1;
    }
    px = (u16)(e->x.HALF.HI + em0b_trapCheckOffsets[index + 2]);
    py = (u16)(e->y.HALF.HI + em0b_trapCheckOffsets[index + 3]);
    result = GetCollisionDataAtWorldCoords((s16)px, (s16)py, e->layer);
    if ((py & 8) == 0) {
        result = (u8)(result >> 2);
    }
    if ((px & 8) == 0) {
        result = (u8)(result >> 1);
    }
    return result & 1;
}
