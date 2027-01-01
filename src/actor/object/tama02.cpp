#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "global.h"
#include "actor/object/tama02.h"
#include "engine/sound/sound_api.h"
#include "engine/player.h"
#include "engine/sine_table.h"

// Actor tama02: holds a partner (a player or a kind 8 object), whirls it around its child and throws it off.

#define PARTNER(e) (VARS(Vars_Tama02, e)->partner)

// Word at offset 4 of the partner: nonzero while the partner is attached (guess).
#define PARTNER_LINK(partner) (((u32 *)(partner))[1])

extern "C" {
void Tama02(Entity *e);
}

void tama02_init(Entity *e);
void tama02_move(Entity *e);
void tama02_tobashi(Entity *e);

static u8 tama02_dropRupees[] = {5, 5, 20, 50, 20, 5, 1, 5}; // Rupee values the carried player drops
// Height at which the partner is thrown off, per parent kind
static const s8 tama02_tobashiHeights[] = {0, -28, -44, -60};
// Horizontal and vertical swing radius for every 4 pixels of height
static const u16 tama02_swingRadii[] = {
    6, 2, 6, 2, 6, 2, 6, 2, 7, 3, 7, 3, 7, 3, 7, 3,
    8, 4, 8, 4, 8, 4, 8, 4, 9, 5, 9, 5, 9, 5, 9, 5,
    10, 6, 10, 6, 10, 6, 10, 6, 11, 7, 11, 7, 11, 7, 11, 7,
    12, 8, 12, 8, 12, 8, 12, 9, 13, 9, 13, 9,
};
static const EntityFunc tama02_actions[] = {tama02_init, tama02_move, tama02_tobashi}; // Indexed by e->action

// Runs the handler of the current action and keeps the partner with it. When its health or the partner is gone, lets
// the partner go and removes itself.
void Tama02(Entity *e) {
    tama02_actions[e->action](e);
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


// Whirls the partner around the child. Either it rises until it is thrown off (a player drops rupees now and then), or
// the player loses hearts until time, helped by pressing keys, frees them.
void tama02_move(Entity *e) {
    if (VARS(Vars_Tama02, e)->partner->objKind == 1) {
        if (PlCanBeMoved(VARS(Vars_Tama02, e)->partner) == 0) {
            e->health = 0;
            return;
        }
        playerWork[VARS(Vars_Tama02, e)->partner->type].itemsBlocked = 1;
    }
    if (e->child->health == 0) {
        tobashiInit(e);
        return;
    }
    e->direction = e->direction - 8;
    if ((VARS(Vars_Tama02Parent, e->parent)->flags & 1) || VARS(Vars_Tama02, e)->partner->objKind != 1) {
        e->z.WORD -= 0x8000;
        e->x.WORD = e->child->x.WORD + (trigTable[e->direction] << 8) * tama02_swingRadii[(((-e->z.HALF.HI) >> 2) * 2)];
        e->y.WORD = e->child->y.WORD - (trigTable[e->direction + 0x40] << 8) * tama02_swingRadii[(((-e->z.HALF.HI) >> 2) * 2) + 1] - 6;
        if (VARS(Vars_Tama02Parent, e->parent)->flags & 1) {
            if (e->z.HALF.HI < -0x58) {
                tobashiInit(e);
            }
        } else if (tama02_tobashiHeights[VARS(Vars_Tama02Parent, e->parent)->parentKind] > e->z.HALF.HI) {
            tobashiInit(e);
        }
        if (VARS(Vars_Tama02, e)->partner->objKind != 1) {
            return;
        }
        VARS(Vars_Tama02, e)->partner->timer = 0xff;
        VARS(Vars_Tama02, e)->resetTimer--;
        if (VARS(Vars_Tama02, e)->resetTimer == 0) {
            VARS(Vars_Tama02, e)->resetTimer = (Random() & 0xf) + 0x18;
            DropRupeeDir(VARS(Vars_Tama02, e)->partner->type, tama02_dropRupees[Random() & 7], ((e->direction + 4) >> 3) & 0x1f);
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
        e->x.WORD = e->child->x.WORD + (trigTable[e->direction] << 8) * tama02_swingRadii[(((-e->z.HALF.HI) >> 2) * 2)];
        e->y.WORD = e->child->y.WORD - (trigTable[e->direction + 0x40] << 8) * tama02_swingRadii[(((-e->z.HALF.HI) >> 2) * 2) + 1] - 6;
    }
}

// Flies (tobashi: sending flying) until it lands, then clears the health and puts the partner there with invincibility
// frames.
void tama02_tobashi(Entity *e) {
    tamaMove2(e);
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
    threshold = (s32)tama02_tobashiHeights[VARS(Vars_Tama02Parent, e->parent)->parentKind] + 4;
    if (threshold > e->z.HALF.HI) {
        e->type2 = 1;
        e->zVelocity = 0x1c000;
        e->speed = 0x180;
    } else {
        e->zVelocity = 0xc000;
        e->speed = 0x200;
    }
}
