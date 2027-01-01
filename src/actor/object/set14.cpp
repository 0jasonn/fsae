#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set14.h"
#include "engine/player.h"
#include "actor/object/heart_lift.h"
#include "actor/object/set14_2.h"

// Magnet post (module set14), set object 0x14: players using the magnetic glove are swung around it.

void set14_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set14_anim0[] = {
    0, 40, 0, 0, 1, 4, 0, 1, 2, 4, 0, 2, 3, 4, 0, 3, 4, 40, 0, 4, 5, 4, 0, 5,
    6, 4, 0, 6, 7, 4, 0, 0x87, 0x20, 0,
};

// (dx, dy) pairs of the rotation path, indexed by turn state
static const s8 set14_kaitenOffsets[] = {
    0, -14, 5, -13, 10, -10, 13, -5, 14, 0, 13, 5, 10, 10, 5, 13, 0, 14, -5, 13, -10, 10, -13, 5, -14, 0, -13, -5,
    -10, -10, -5, -13,
};
static const EntityFunc set14_stateTable[] = {set14_init, set14_move}; // indexed by e->action
extern const u8 *const set14_anims[] = {set14_anim0};

// Runs the handler of the current action.
void Set14(Entity *e) {
    set14_stateTable[e->action](e);
}

// set14_init, 0x0206489c: shows the actor and writes the cell under it (0x10f, then 0xf) before starting the
// first action.
void set14_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->drawFlags.sortPriority = 1;
    e->action++;
    SetCellKind(0x10f,
                  ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6), e->layer);
    SetCollisionData(0xf, ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6),
                  e->layer);
    InitAnimationForceUpdate(e, 0);
}

typedef struct Vars_Set14Move {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u8 turnState[4]; // per rider type: state of the turn along the path, read by plkaiten
    /* 7c */ u8 prevFrame;    // copy of the frame taken at the start of each move
    /* 7d */ u8 turnMask;     // bit per rider type: that rider is being turned
} Vars_Set14Move;

// Animates and swings the players whose magnetFlags bits 0 and 1 are set (plkaiten).
void set14_move(Entity *e) {
    u8 result;

    VARS(Vars_Set14Move, e)->prevFrame = e->frame;
    UpdateAnimationSingleFrame(e);
    result = 0;
    if ((playerWork[0].magnetFlags & 3) == 3) {
        result |= plkaiten(e, playerWork[0].entity);
    }
    if ((playerWork[1].magnetFlags & 3) == 3) {
        result |= plkaiten(e, playerWork[1].entity);
    }
    if ((playerWork[2].magnetFlags & 3) == 3) {
        result |= plkaiten(e, playerWork[2].entity);
    }
    if ((playerWork[3].magnetFlags & 3) == 3) {
        result |= plkaiten(e, playerWork[3].entity);
    }
    VARS(Vars_Set14Move, e)->turnMask &= result;
}

// Turns the player other around the object while it is within 16 pixels, one step per animation frame, until the way is
// blocked. Returns the bit of its type while it is carried, else 0. (kaiten = rotation.)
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
            x = (s16)(e->x.HALF.HI + set14_kaitenOffsets[turn[type]]);
            y = (s16)(e->y.HALF.HI + set14_kaitenOffsets[turn[type] + 1]);
            if (GetCollisionDataAtWorldCoords(x, y, e->layer) != 0xf) {
                other->x.HALF.HI = x;
                other->y.HALF.HI = y;
                return flagBits[other->type];
            }
            playerWork[other->type].magnetFlags &= 0xbf;
        }
    }
    return 0;
}
