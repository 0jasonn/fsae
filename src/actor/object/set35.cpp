#include "engine/functions.h"
#include "engine/player.h"
#include "engine/frame_counter.h"
#include "global.h"
#include "engine/objwork.h"

// Actor set35: a bumper fixed in place that knocks away what touches it and shakes; type 1 also gives out objects for a
// limited time.

extern u16 playerKeysPrev[];       // per-player flag halfwords, bit 12 tested

// Actor fields of the Set35 family, file-local.
typedef struct Vars_Set35 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ s32 homeX;      // rest position written back to the actor
    /* 64 */ s32 homeY;
    /* 68 */ s32 cycleCounter; // counts down once per 60 subtimer ticks
    /* 6c */ u32 frameTicks;   // incremented while the actor is active
} Vars_Set35;

void set35_init(Entity *e);
void set35_move(Entity *e);

static EntityFunc set35_actions[] = {set35_init, set35_move}; // indexed by action
static u8 set35_hitbox[] = {0, 0, 6, 3, 3, 6, 6, 6};
// Added to the knockback direction, picked by Random() & 7
static s8 set35_knockbackJitter[] = {0, 0, 1, -1, 2, -2, 3, -3};

// set35 (dispatcher), 0x0206b068: runs the state function for the current action.
void set35(Entity *e) {
    set35_actions[e->action](e);
}

// set35_init, 0x0206b084: sets the hitbox and hit settings, remembers the rest position and sets the type 1 time limit
// (type2 * 5 + 10).
void set35_init(Entity *e) {
    Vars_Set35 *v = VARS(Vars_Set35, e);
    u8 nextAction = e->action + 1;
    e->action = nextAction;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->hitbox = set35_hitbox;
    e->hurtType = 0x38;
    e->hitType = 0x1f;
    e->statusFlags = 0xc9;
    e->collisionMask = 0x55;
    e->attackKnockback = -0x10 - (Random() & 7);
    v->homeX = e->x.HALF.HI;
    v->homeY = e->y.HALF.HI;
    v->cycleCounter = e->type2 * 5 + 10;
    e->type2 = 0;
    InitAnimationForceUpdate(e, e->type);
}

// On a hit turns the knockback of the other entity by a random step and shakes for 30 frames; type 1 also drops a set-0
// object, of a higher type the longer it has been active. Turns into type 0 when the time limit ends.
void set35_move(Entity *e) {
    Vars_Set35 *v = VARS(Vars_Set35, e);
    Entity *contacted;
    Entity *spawned;
    u8 timerStart;

    if (e->contactFlags & 0x80) {
        if (!(KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && e->contactedEntity->objKind == 1 &&
              (playerKeysPrev[e->contactedEntity->type] & 0x1000) != 0 &&
              playerWork[e->contactedEntity->type].magnetFlags == 0)) {
            timerStart = 0x1e;
            e->timer = timerStart;
            contacted = e->contactedEntity;
            contacted->knockbackDirection = (contacted->knockbackDirection + set35_knockbackJitter[Random() & 7]) & 0x1f;
            e->attackKnockback = (s8)(timerStart - 0x2e - (Random() & 7));
            e->iframes = 0xfc;
            if (!(playerKeysPrev[e->contactedEntity->type] & 0x1000) && e->type == 1) {
                if (objWorkCount < 0x70) {
                    s32 kind = 1;
                    e->type2 = 1;
                    if (v->frameTicks >= 0x12c) {
                        if (v->frameTicks < 0x1e0) {
                            kind = 2;
                        } else {
                            kind = 3;
                            if (v->frameTicks >= 0x384) {
                                kind = 8;
                            }
                        }
                    }
                    spawned = GetSetWork(0, (u8)kind, 1);
                    if (spawned != 0) {
                        ObjPosCopy(e, spawned);
                        spawned->direction = (Random() & 0x1f) | 0x80;
                    }
                }
            }
            EnqueueSFX(0x8c);
        }
    }

    if (e->type == 1 && e->type2 != 0) {
        e->subtimer--;
        if (e->subtimer == 0) {
            e->subtimer = 0x3c;
            v->cycleCounter = v->cycleCounter - 1;
        }
        v->frameTicks++;
        if (v->cycleCounter == 0) {
            e->type = 0;
            InitAnimationForceUpdate(e, 0);
        }
    }

    if (e->timer != 0) {
        e->timer--;
        if (frameCounter.frame & 3) {
            return;
        }
        e->x.HALF.HI = v->homeX + (Random() & 3) - 2;
        e->y.HALF.HI = v->homeY + (Random() & 3) - 2;
    } else {
        e->x.HALF.HI = v->homeX;
        e->y.HALF.HI = v->homeY;
    }
}
