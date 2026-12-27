#include "engine/functions.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "global.h"
#include "actor/enemy/em0e_units.h"
#include "actor/enemy/em0e.h"

// Actor em0e, second part: the body (type 2) when hit, dazed and pulled, the middle piece (type 3) and the pulling
// itself (hippariCheck; hippari = pull).

// Hitbox pointers and the action tables of this actor (dsd names: em0e_template, em0e_type1_actions, ...)
extern const u32 em0e_template[];
extern EntityFunc em0e_type0_motiageStates[];
extern EntityFunc em0e_type1_actions[];
extern EntityFunc em0e_type1_motiageStates[];
extern EntityFunc em0e_type2_normalActions[];
extern EntityFunc em0e_type2_actions[];
extern u8 em0e_dieSpawnTypes[];
extern u16 em0e_scrollTable[];
extern EntityFunc em0e_type3_actions[];
extern s8 em0e_type3_moveOffsets[];
extern u16 scrollArgs[3];

// Damage handler of the body: losing health while walking knocks it down, dazed for up to 1200 frames. No knockback
// while it is held or stretched.
void type2_damage(Entity *e) {
    Vars_Em0e *vars;

    if (e->action == 1) {
        vars = VARS(Vars_Em0e, e);
        if (vars->lastHealth != e->health) {
            e->action++;
            e->z.HALF.HI = -10;
            e->zVelocity = 0x12000;
            e->hitType = 0x19;
            e->attackKnockback = 2;
            e->iframes = e->iframes << 1;
            e->knockbackDuration = 0;
            e->hitbox = (const void *)em0e_template[39];
            vars->timeout = 0x4b0;
            e->health = 0xff;
            vars->lastHealth = 0xff;
            e->animationState = 1;
            InitAnimationForceUpdate(e, 1);
        }
    }
    if (VARS(Vars_Em0e, e)->partFlags != 0 || VARS(Vars_Em0e, e)->pieceOffset != 0) {
        e->knockbackDuration = 0;
    }
    GenericKnockback(e, em0e_type2_actions);
}

// Knockback of the body, keeping the two ends with it unless both are held.
void type2_buttobi(Entity *e) {
    Vars_Em0e *vars;
    s32 y;

    func_02084788(e);
    if (e->health == 0) {
        return;
    }
    vars = VARS(Vars_Em0e, e);
    if ((vars->partFlags & 0x44) != 0x44) {
        y = e->y.WORD;
        if ((u16)y != 0xffff) {
            e->y.WORD = y + 1;
        }
        ObjPosCopy(e, vars->body0);
        ObjPosCopy(e, vars->motiage1);
        e->y.WORD--;
    }
    vars->partFlags = 0;
}

// Removes the ends, drops two random items and dies.
void type2_die(Entity *e) {
    Entity *spawn;

    FreeAffineSlot(e);
    PutObjWork(VARS(Vars_Em0e, e)->body0);
    PutObjWork(VARS(Vars_Em0e, e)->motiage1);
    spawn = GetSetWork(0, em0e_dieSpawnTypes[Random() & 7], 1);
    if (spawn != NULL) {
        spawn->direction = 0x88;
        ObjPosCopy(e, spawn);
    }
    spawn = GetSetWork(0, em0e_dieSpawnTypes[Random() & 7], 1);
    if (spawn != NULL) {
        spawn->direction = 0x98;
        ObjPosCopy(e, spawn);
    }
    EmDie(e);
}

// Sets up picture, hitbox and the pull distance that breaks it (0x20).
void em0e_type2_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 6;
    e->statusFlags |= 0x80;
    e->hitbox = (const void *)em0e_template[38];
    VARS(Vars_Em0e, e)->lastHealth = e->health;
    e->action++;
    e->timer = 1;
    VARS(Vars_Em0e, e)->breakDistance = 0x20;
    InitAnimationForceUpdate(e, 0);
}

// Walks, taking a random direction every 30 frames. Just after getting up it first restores its hitbox and picture.
void em0e_type2_move(Entity *e) {
    if (e->animationState == 2) {
        e->hitType = 0x18;
        e->hitbox = (const void *)em0e_template[38];
        e->animationState = 0;
        InitAnimationForceUpdate(e, 0);
        FreeAffineSlot(e);
        VARS(Vars_Em0e, e)->body0->spriteSettings.draw = 0;
        VARS(Vars_Em0e, e)->motiage1->spriteSettings.draw = 0;
    }
    if (--e->timer == 0) {
        e->timer = 0x1e;
        e->direction = Random() & 0x1f;
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// The first four bytes of em0e_template are the s8 x offsets of the dizzy shake (read as s8 here).

// Dizzy state of the type 2 group: while the part is carried (partFlags set) it follows hippariCheck and is
// released when its two pieces are pulled breakDistance apart; otherwise it shakes for the last 0x3c frames of the timeout
// and then returns to the previous action. The pieces are scaled by the pull distance; when released, both pulling
// players are freed.
void type2_piyori(Entity *e) {
    Vars_Em0e *vars = VARS(Vars_Em0e, e);
    s16 offset;
    u32 result;
    PlayerData *player;

    if (e->animationState == 1) {
        UpdateAnimationSingleFrame(e);
        result = GravityUpdate(e, 0x2000);
        if (result >= 2) {
            return;
        }
        if (result == 0) {
            e->animationState = 2;
            vars->body0->spriteSettings.draw = 1;
            vars->motiage1->spriteSettings.draw = 1;
        }
        EnqueueSFX(0x54);
        return;
    }
    if ((e->frame & 1) == 0) {
        InitAnimationForceUpdate(e, 2);
        AllocAffineSlot(e);
        e->spriteSettings.affineMode |= 2;
    }
    e->groundFxOffsetY = 6;
    if (vars->partFlags != 0) {
        hippariCheck(e);
        offset = vars->motiage1->x.HALF.HI - vars->body0->x.HALF.HI;
        if (offset != 0) {
            e->groundFxOffsetY = 0;
        }
        if (vars->breakDistance <= offset) {
            e->health = 0;
            EnqueueSFX(0x22e);
        }
    } else {
        vars->timeout--;
        if (vars->timeout == 0) {
            e->action--;
            e->timer = 1;
            e->attackKnockback = 0xc;
            EnqueueSFX(0x96);
        } else if (vars->timeout <= 0x3c) {
            e->x.HALF.HI += ((const s8 *)em0e_template)[vars->timeout & 3];
        }
    }
    if (e->health != 0) {
        offset = vars->motiage1->x.HALF.HI - vars->body0->x.HALF.HI;
        vars->pieceOffset = offset;
        if (offset != 0) {
            e->child->spriteSettings.draw = 1;
            e->timer = offset;
        } else {
            e->child->spriteSettings.draw = 0;
        }
        scrollArgs[0] = em0e_scrollTable[offset * 2];
        scrollArgs[1] = em0e_scrollTable[offset * 2 + 1];
        scrollArgs[2] = 0;
        ObjAffineSet2((KnifeObjAffineSrcData *)scrollArgs, e);
        if ((vars->partFlags & 0xc) == 0) {
            RegisterCarryEntity(vars->body0);
        }
        if ((vars->partFlags & 0xc0) == 0) {
            RegisterCarryEntity(vars->motiage1);
        }
    } else {
        player = &playerWork[vars->partFlags & 3];
        player->heldObject = 0;
        player->entity->knockbackDirection = 0x18;
        player->entity->knockbackDuration = 8;
        player = &playerWork[(vars->partFlags >> 4) & 3];
        player->heldObject = 0;
        player->entity->knockbackDirection = 8;
        player->entity->knockbackDuration = 8;
    }
}

// Runs the handler of the current action of the middle piece.
void em0e_type3(Entity *e) {
    em0e_type3_actions[e->action](e);
}

// Starts the middle piece hidden.
void type3_init(Entity *e) {
    e->spriteSettings.draw = 0;
    e->action++;
    InitAnimationForceUpdate(e, 5);
}

// Follows the body, shifted in y by the stretch in timer; removes itself when the body has no health left.
void type3_move(Entity *e) {
    Entity *parent = e->parent;

    if (parent->health != 0) {
        ObjPosCopy(parent, e);
        e->y.WORD--;
        e->y.HALF.HI += em0e_type3_moveOffsets[e->timer >> 1];
        UpdateAnimationSingleFrame(e);
    } else {
        PutObjWork(e);
    }
}

extern const u8 em0e_pullStrengthTable[]; // em0e_pullStrengthTable: knockback of a released puller, indexed by distance >> 2

// partFlags holds the two pullers (bits 0-1 and 4-5: player index; bits 2-3 and 6-7: which side pulls). With one
// side pulling, that player drags its part (and the group) while the pieces are together and is released with a
// knockback once they are apart; with both pulling, the pieces are pulled apart and the group stays between them.
void hippariCheck(Entity *e) {
    Entity *puller1;
    s16 old;
    s16 delta;
    u8 idx2;
    Entity *puller2;
    u8 flags;
    u8 idx1;
    s16 diff;
    Vars_Em0e *vars = VARS(Vars_Em0e, e);
    void *app;
    u8 mode;

    flags = vars->partFlags;
    diff = vars->motiage1->x.HALF.HI - vars->body0->x.HALF.HI;
    idx1 = flags & 3;
    idx2 = (flags & 0x30) >> 4;
    puller1 = playerWork[idx1].entity;
    puller2 = playerWork[idx2].entity;
    app = KnifeApp_getInstance();
    mode = vars->partFlags & 0xcc;
    switch (mode) {
    case 0xc:
        if (diff == 0) {
            old = puller1->x.HALF.HI;
            LinearMoveDirection(puller1, 0x40, 0x18);
            e->x.HALF.HI += (s16)(puller1->x.HALF.HI - old);
            if (vars->bothPullFlags != 0) {
                vars->bothPullFlags = 0;
                EnqueueSFX(0x96);
            }
            return;
        }
    case 4:
        if (diff == 0) {
            return;
        }
        playerWork[idx1].heldObject = 0;
        puller1->knockbackDirection = 0x18;
        puller1->knockbackDuration = em0e_pullStrengthTable[diff >> 2];
        puller1->iframes = -em0e_pullStrengthTable[diff >> 2];
        e->x.HALF.HI = vars->body0->x.HALF.HI;
        if (KnifeApp_isWirelessMode(app) == 0 && mode != 4) {
            puller1->knockbackDuration = 0;
        }
        if (vars->bothPullFlags != 0) {
            vars->bothPullFlags = 0;
            EnqueueSFX(0x96);
        }
        return;
    case 0xc0:
        if (diff == 0) {
            old = puller2->x.HALF.HI;
            LinearMoveDirection(puller2, 0x40, 8);
            e->x.HALF.HI += (s16)(puller2->x.HALF.HI - old);
            if (vars->bothPullFlags != 0) {
                vars->bothPullFlags = 0;
                EnqueueSFX(0x96);
            }
            return;
        }
    case 0x40:
        if (diff == 0) {
            return;
        }
        playerWork[idx2].heldObject = 0;
        puller2->knockbackDirection = 8;
        puller2->knockbackDuration = em0e_pullStrengthTable[diff >> 2];
        puller2->iframes = -em0e_pullStrengthTable[diff >> 2];
        e->x.HALF.HI = vars->motiage1->x.HALF.HI;
        if (KnifeApp_isWirelessMode(app) == 0 && mode != 0x40) {
            puller2->knockbackDuration = 0;
        }
        if (vars->bothPullFlags != 0) {
            vars->bothPullFlags = 0;
            EnqueueSFX(0x96);
        }
        return;
    case 0x44:
        if (diff == 0) {
            return;
        }
        old = vars->body0->x.HALF.HI;
        LinearMoveDirection(vars->body0, 0x20, 8);
        puller1->x.HALF.HI += (s16)(vars->body0->x.HALF.HI - old);
        old = vars->motiage1->x.HALF.HI;
        LinearMoveDirection(vars->motiage1, 0x20, 0x18);
        puller2->x.HALF.HI += (s16)(vars->motiage1->x.HALF.HI - old);
        if (vars->bothPullFlags != 0) {
            vars->bothPullFlags = 0;
            EnqueueSFX(0x96);
        }
        return;
    case 0x4c:
        old = puller1->x.HALF.HI;
        LinearMoveDirection(puller1, 0x40, 0x18);
        delta = puller1->x.HALF.HI - old;
        puller2->x.HALF.HI += delta;
        e->x.HALF.HI += delta;
        vars->body0->x.HALF.HI += delta;
        vars->motiage1->x.HALF.HI += delta;
        old = vars->motiage1->x.HALF.HI;
        if (old - vars->body0->x.HALF.HI != 0) {
            LinearMoveDirection(vars->motiage1, 0x20, 0x18);
            puller2->x.HALF.HI += (s16)(vars->motiage1->x.HALF.HI - old);
            e->x.HALF.HI = (vars->motiage1->x.HALF.HI + vars->body0->x.HALF.HI) >> 1;
        }
        if (vars->bothPullFlags != 0) {
            vars->bothPullFlags = 0;
            EnqueueSFX(0x96);
        }
        return;
    case 0xc4:
        old = puller2->x.HALF.HI;
        LinearMoveDirection(puller2, 0x40, 8);
        delta = puller2->x.HALF.HI - old;
        puller1->x.HALF.HI += delta;
        e->x.HALF.HI += delta;
        vars->body0->x.HALF.HI += delta;
        vars->motiage1->x.HALF.HI += delta;
        old = vars->body0->x.HALF.HI;
        if (vars->motiage1->x.HALF.HI - old != 0) {
            LinearMoveDirection(vars->body0, 0x20, 8);
            puller1->x.HALF.HI += (s16)(vars->body0->x.HALF.HI - old);
            e->x.HALF.HI = (vars->motiage1->x.HALF.HI + vars->body0->x.HALF.HI) >> 1;
        }
        if (vars->bothPullFlags != 0) {
            vars->bothPullFlags = 0;
            EnqueueSFX(0x96);
        }
        return;
    case 0xcc:
        old = puller1->x.HALF.HI;
        LinearMoveDirection(puller1, 0x40, 0x18);
        delta = puller1->x.HALF.HI - old;
        vars->body0->x.HALF.HI += delta;
        old = puller2->x.HALF.HI;
        LinearMoveDirection(puller2, 0x40, 8);
        delta = puller2->x.HALF.HI;
        delta -= old;
        vars->motiage1->x.HALF.HI += delta;
        e->x.HALF.HI = (vars->body0->x.HALF.HI + vars->motiage1->x.HALF.HI) / 2;
        if ((vars->bothPullFlags & 4) == 0) {
            vars->bothPullFlags |= 4;
            EnqueueSFX(0x55);
        }
        return;
    default:
        return;
    }
}
