#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "global.h"
#include "actor/object/tama02.h"
#include "engine/sound/sound_api.h"

// tama02.cpp: 0x0207e0b4 .. 0x0207e5c0, 5 functions. Address -> name:
//   0x0207e0b4 Tama02, 0x0207e15c tama02_init, 0x0207e220 tama02_move, 0x0207e51c tama02_tobashi,
//   0x0207e560 tobashiInit

extern const EntityFunc data_020dcb98[]; // action table of the tama02 family

#define PARTNER(e) (VARS(Vars_Tama02, e)->partner)

// Word at offset 4 of the partner: nonzero while the partner is attached (guess).
#define PARTNER_LINK(partner) (((u32 *)(partner))[1])

// Tama02 (0x0207e0b4): runs the action. While alive and attached it follows its partner; otherwise it releases the
// partner (an object of kind 1 gets its timer reset, a kind 8 id 4 object its low flags cleared) and is removed.
extern "C" {
void Tama02(Entity *e);
}

void Tama02(Entity *e) {
    data_020dcb98[e->action](e);
    if (e->health == 0 || PARTNER_LINK(PARTNER(e)) == 0) {
        if (PARTNER_LINK(PARTNER(e)) != 0) {
            if (PARTNER(e)->objKind == 1) {
                PARTNER(e)->timer = 1;
                PARTNER(e)->zVelocity = 0;
            } else if (PARTNER(e)->objKind == 8 && PARTNER(e)->objId == 4) {
                PARTNER(e)->carryFlags &= 0xf0;
            }
        }
        PARTNER(e)->child = NULL;
        PutObjWork(e);
    } else {
        ObjPosCopy(e, PARTNER(e));
    }
}

// tama02 family, address -> name (original names from symbols.txt):
//   0x0207e15c tama02_init, 0x0207e220 tama02_move

// tama02_init, 0x0207e15c. Starts the actor on its partner: sets the timer and the facing, copies the partner's
// hitbox, and gives a player partner the state used while it is carried.
void tama02_init(Entity *e) {
    PlayerData *player;
    e->action = 1;
    e->timer = 0x3c;
    e->type2 = 0;
    e->direction = GetFacingDirection(e, VARS(Vars_Tama02, e)->partner) << 3;
    e->z.WORD = 0;
    e->hitbox = VARS(Vars_Tama02, e)->partner->hitbox;
    VARS(Vars_Tama02, e)->swingTimer = 0x12c;
    VARS(Vars_Tama02, e)->resetTimer = (Random() & 0xf) + 0x18;
    if (VARS(Vars_Tama02, e)->partner->objKind == 1) {
        player = &playerWork[VARS(Vars_Tama02, e)->partner->type];
        player->state = 0xe;
        player->stateTimer = 0xc1;
        player->stateParam = 2;
        player->stateDuration = 0xff;
        VARS(Vars_Tama02, e)->partner->animationState = 0;
    } else if (VARS(Vars_Tama02, e)->partner->objKind == 8 && VARS(Vars_Tama02, e)->partner->objId == 4) {
        VARS(Vars_Tama02, e)->partner->carryFlags = (VARS(Vars_Tama02, e)->partner->carryFlags & 0xf0) | 6;
    }
}

extern const s16 trigTable[];
extern const u16 data_020dcba4[];

void tama02_move(Entity *e) {
    if (VARS(Vars_Tama02, e)->partner->objKind == 1) {
        if (func_020860dc(VARS(Vars_Tama02, e)->partner) == 0) {
            e->health = 0;
            return;
        }
        data_0212ceca[VARS(Vars_Tama02, e)->partner->type * 0x94] = 1;
    }
    if (e->child->health == 0) {
        tobashiInit(e);
        return;
    }
    e->direction = e->direction - 8;
    if ((VARS(Vars_Tama02Parent, e->parent)->flags & 1) || VARS(Vars_Tama02, e)->partner->objKind != 1) {
        e->z.WORD -= 0x8000;
        e->x.WORD = e->child->x.WORD + (trigTable[e->direction] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2)];
        e->y.WORD = e->child->y.WORD - (trigTable[e->direction + 0x40] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2) + 1] - 6;
        if (VARS(Vars_Tama02Parent, e->parent)->flags & 1) {
            if (e->z.HALF.HI < -0x58) {
                tobashiInit(e);
            }
        } else if (data_020dcb94[VARS(Vars_Tama02Parent, e->parent)->parentKind] > e->z.HALF.HI) {
            tobashiInit(e);
        }
        if (VARS(Vars_Tama02, e)->partner->objKind != 1) {
            return;
        }
        VARS(Vars_Tama02, e)->partner->timer = 0xff;
        VARS(Vars_Tama02, e)->resetTimer--;
        if (VARS(Vars_Tama02, e)->resetTimer == 0) {
            VARS(Vars_Tama02, e)->resetTimer = (Random() & 0xf) + 0x18;
            DropRupeeDir(VARS(Vars_Tama02, e)->partner->type, data_02117ba0[Random() & 7], ((e->direction + 4) >> 3) & 0x1f);
        }
    } else {
        VARS(Vars_Tama02, e)->partner->timer = 0xff;
        if (--e->timer == 0) {
            e->timer = 0x3c;
            AddHeart(VARS(Vars_Tama02, e)->partner, -2);
            VARS(Vars_Tama02, e)->partner->iframes = 0x1e;
            PlSoundReq(VARS(Vars_Tama02, e)->partner, 0xc3);
        }
        if (playerKeys[VARS(Vars_Tama02, e)->partner->type] != 0) {
            if (VARS(Vars_Tama02, e)->swingTimer < 8) {
                VARS(Vars_Tama02, e)->swingTimer = 0;
            } else {
                VARS(Vars_Tama02, e)->swingTimer -= 8;
            }
        } else {
            VARS(Vars_Tama02, e)->swingTimer--;
        }
        if (VARS(Vars_Tama02, e)->swingTimer == 0) {
            tobashiInit(e);
            return;
        }
        if (VARS(Vars_Tama02, e)->partner->z.HALF.HI < -8) {
            tobashiInit(e);
            return;
        }
        e->x.WORD = e->child->x.WORD + (trigTable[e->direction] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2)];
        e->y.WORD = e->child->y.WORD - (trigTable[e->direction + 0x40] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2) + 1] - 6;
    }
}

// tama02 family, address -> name (original names from symbols.txt):
//   0x0207e51c tama02_tobashi, 0x0207e560 tobashiInit

// tama02_tobashi, 0x0207e51c. Clears the health and gives the partner invincibility frames when the sideways move
// ends without a collision; otherwise it returns early.
void tama02_tobashi(Entity *e) {
    func_0208b644(e);
    if (UpdateGravity(e, 0x2800) != 0) {
        return;
    }
    e->health = 0;
    VARS(Vars_Tama02, e)->partner->iframes = 0xe2;
    ObjPosCopy(e, VARS(Vars_Tama02, e)->partner);
}

// tobashiInit, 0x0207e560. Turns the actor to the partner's side, sets the arc speed from the parent's kind and
// starts the falling state (action 2).
void tobashiInit(Entity *e) {
    s32 threshold;
    e->action = 2;
    e->direction = (u8)(((s32)(u8)(e->direction - 0x40)) >> 3);
    threshold = (s32)data_020dcb94[VARS(Vars_Tama02Parent, e->parent)->parentKind] + 4;
    if (threshold > e->z.HALF.HI) {
        e->type2 = 1;
        e->zVelocity = 0x1c000;
        e->speed = 0x180;
    } else {
        e->zVelocity = 0xc000;
        e->speed = 0x200;
    }
}
