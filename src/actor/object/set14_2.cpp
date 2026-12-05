#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/heart_lift.h"
#include "actor/object/set14_2.h"

// Set14 actor, second unit (module set14). Address -> name:
//   0x02064964 set14_move (original name set14_move(OBJ_WORK_*))
//   0x02064a20 plkaiten (original name plkaiten(OBJ_WORK_*, OBJ_WORK_*))

typedef struct Vars_Set14Move {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u8 turnState[4]; // per rider type: state of the turn along the path, read by plkaiten
    /* 7c */ u8 prevFrame;    // copy of the frame taken at the start of each move
    /* 7d */ u8 turnMask;     // bit per rider type: that rider is being turned
} Vars_Set14Move;

void set14_move(Entity *e) {
    u8 result;

    VARS(Vars_Set14Move, e)->prevFrame = e->frame;
    UpdateAnimationSingleFrame(e);
    result = 0;
    if ((playerWork[0].unk_0f & 3) == 3) {
        result |= plkaiten(e, playerWork[0].entity);
    }
    if ((playerWork[1].unk_0f & 3) == 3) {
        result |= plkaiten(e, playerWork[1].entity);
    }
    if ((playerWork[2].unk_0f & 3) == 3) {
        result |= plkaiten(e, playerWork[2].entity);
    }
    if ((playerWork[3].unk_0f & 3) == 3) {
        result |= plkaiten(e, playerWork[3].entity);
    }
    VARS(Vars_Set14Move, e)->turnMask &= result;
}

// plkaiten, 0x02064a20: turns the rider `other` along the path of the set14 platform while it stands within 16 pixels of
// it. Returns the rider's type bit when it is still being carried, else 0.
u8 plkaiten(Entity *e, Entity *other) {
    Vars_Set14Move *v = VARS(Vars_Set14Move, e);
    u8 *turn;
    u8 type;
    s16 x;
    s16 y;
    int dir;
    u8 state;

    if ((u16)(s16)(e->x.HALF.HI - other->x.HALF.HI + 0x10) <= 0x20) {
        if ((u16)(s16)(e->y.HALF.HI - other->y.HALF.HI + 0x10) <= 0x20) {
            type = other->type;
            turn = v->turnState;
            if ((v->turnMask & flagBits[type]) == 0) {
                if (e->frame & 3) {
                    return 0;
                }
                dir = (GetFacingDirection(e, other) + 4) & 0x18;
                if (((dir ^ 0x10) >> 2) != other->animationState) {
                    return 0;
                }
                turn[type] = dir;
                v->turnMask |= (u8)flagBits[other->type];
            } else if (e->frame != v->prevFrame) {
                state = (turn[type] + 2) & 0x1e;
                dir = (((state + 2) & 0x18) ^ 0x10) >> 2;
                turn[type] = state;
                other->animationState = dir;
                if (other->animationState == 6) {
                    other->spriteSettings.flipX = 1;
                } else {
                    other->spriteSettings.flipX = 0;
                }
            }
            x = (s16)(e->x.HALF.HI + data_020da10c[turn[type]]);
            y = (s16)(e->y.HALF.HI + data_020da10c[turn[type] + 1]);
            if (func_02083d30(x, y, e->layer) != 0xf) {
                other->x.HALF.HI = x;
                other->y.HALF.HI = y;
                return flagBits[other->type];
            }
            playerWork[other->type].unk_0f &= 0xbf;
        }
    }
    return 0;
}
