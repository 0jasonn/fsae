#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "actor/enemy/em00.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "actor/enemy/em0e.h"
#include "actor/enemy/em0e_units.h"

// Actor em0e: an enemy that players grab at its two ends and pull apart. It is made of four objects: the left end
// (type 0), the right end (type 1), the body (type 2) and the stretching middle (type 3).

extern u16 scrollArgs[3]; // scale x, scale y, rotation for ObjAffineSet2

void em0e_type0_init(Entity *e);
void em0e_type0_nop(Entity *e);
void type0_motiage(Entity *e);
void motiage1_move(Entity *e);
void em0e_type2_actionDec(Entity *e);
void em0e_type1_init(Entity *e);
void em0e_type1_nop(Entity *e);
void type1_motiage(Entity *e);
void motiage0_move(Entity *e);
void em0e_type0_actionDec(Entity *e);
void type3_init(Entity *e);
void type3_move(Entity *e);
void em0e_type2_init(Entity *e);
void em0e_type2_move(Entity *e);
void type2_piyori(Entity *e);
void em0e_type0(Entity *e);
void em0e_type1(Entity *e);
void em0e_type2(Entity *e);
void em0e_type3(Entity *e);
void type2_normal(Entity *e);
void type2_damage(Entity *e);
void type2_buttobi(Entity *e);
void type2_die(Entity *e);

static const EntityFunc em0e_type0Actions[] = {em0e_type0_init, em0e_type0_nop, type0_motiage};
static const u8 em0e_downHitbox[] = {0, 0, 6, 3, 3, 6, 6, 4};
static const EntityFunc em0e_type1_motiageStates[] = {motiage1_move, em0e_type2_actionDec};
static const u8 em0e_rightHitbox[] = {4, 1, 0, 0, 0, 0, 1, 1};
static const EntityFunc em0e_type1_actions[] = {em0e_type1_init, em0e_type1_nop, type1_motiage};
static const EntityFunc em0e_type0_motiageStates[] = {motiage0_move, em0e_type0_actionDec};
static const u8 em0e_bodyHitbox[] = {0, 0, 6, 3, 3, 6, 6, 5};
static const u8 em0e_leftHitbox[] = {0xfc, 1, 0, 0, 0, 0, 1, 1};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em0e_anim0[] = {
    0, 15, 0, 0x40, 1, 8, 0, 0x40, 2, 9, 0, 0x40, 3, 14, 0, 0x40, 4, 8, 0, 0x40, 5, 6, 0, 0x40,
    6, 6, 0, 0x40, 7, 6, 0, 0xc0, 0x20, 0,
};
static const u8 em0e_anim1[] = {8, 5, 0, 0, 9, 255, 0, 0x80, 4, 0};
static const u8 em0e_anim2[] = {12, 255, 0, 0x81, 4, 0};
static const u8 em0e_anim3[] = {10, 255, 0, 0x80, 4, 0};
static const u8 em0e_anim4[] = {11, 255, 0, 0x80, 4, 0};
static const u8 em0e_anim5[] = {13, 8, 0, 0, 14, 8, 0, 0x80, 8, 0};

static const EntityFunc em0e_type3_actions[] = {type3_init, type3_move};
static const s8 em0e_piyoriSway[] = {-1, 1, 1, -1};
static const EntityFunc em0e_type2_normalActions[] = {em0e_type2_init, em0e_type2_move, type2_piyori};
static const EntityFunc em0e_typeActions[] = {em0e_type0, em0e_type1, em0e_type2, em0e_type3};
// Knockback of a released puller, indexed by distance >> 2
static const u8 em0e_pullStrengthTable[] = {4, 8, 12, 16, 20, 22, 24, 26};
static const u8 *const em0e_hitboxes[] = {em0e_bodyHitbox, em0e_downHitbox, em0e_leftHitbox, em0e_rightHitbox};
extern const u8 *const em0e_anims[] = {em0e_anim0, em0e_anim1, em0e_anim2, em0e_anim3, em0e_anim4, em0e_anim5};

static const u8 em0e_dieSpawnTypes[] = {6, 2, 3, 2, 2, 3, 2, 2};
static const EntityFunc em0e_type2_actions[] = {
    type2_normal, type2_damage, type2_buttobi, type2_die, GenericConfused, EnemyVanish,
};
static s8 em0e_type3_moveOffsets[] = {3, 3, 2, 2, 2, 1, 1, 1, 0, 0, 0, 0};
// Two scroll arguments for every pixel the body is stretched
static const u16 em0e_scrollTable[] = {
    0x140, 0xe0, 0x136, 0xe4, 0x12c, 0xe8, 0x122, 0xec, 0x118, 0xf0, 0x10e, 0xf4, 0x104, 0xf8, 0xfa, 0xfc,
    0xf0, 0x100, 0xe6, 0x104, 0xdc, 0x108, 0xd2, 0x10c, 0xc8, 0x110, 0xbe, 0x114, 0xb4, 0x118, 0xaa, 0x11c,
    0xa5, 0x120, 0xa0, 0x122, 0x9b, 0x124, 0x96, 0x126, 0x91, 0x128, 0x8c, 0x12a, 0x87, 0x12c, 0x82, 0x12e,
    0x7d, 0x130, 0x78, 0x132, 0x73, 0x134, 0x6e, 0x136, 0x66, 0x138, 0x5e, 0x13a, 0x54, 0x13c, 0x48, 0x13e,
};

// Main of em0e: runs the handler of the entity's type.
void Em0e(Entity *e) {
    em0e_typeActions[e->type](e);
}

// State handler of the type 0 variant: runs the handler of the current action.
void em0e_type0(Entity *e) {
    em0e_type0Actions[e->action](e);
}

// Builds the group: this object stays as the invisible left end, and new objects are made for the right end, the body
// and the middle.
void em0e_type0_init(Entity *e) {
    Entity *motiage1;
    Entity *center;
    Entity *part3;

    motiage1 = GetObjWork();
    if (motiage1 == NULL) {
        return;
    }
    center = GetObjWork2(motiage1);
    if (center == NULL) {
        return;
    }
    part3 = GetObjWork2(center);
    if (part3 == NULL) {
        return;
    }
    motiage1->objKind = 3;
    center->objKind = 3;
    part3->objKind = 3;
    motiage1->objId = 0xe;
    center->objId = 0xe;
    part3->objId = 0xe;
    motiage1->type = 1;
    center->type = 2;
    part3->type = 3;
    ObjPosCopy(e, motiage1);
    EmPalamCopy(e, center);
    VARS(Vars_Em0e, center)->body0 = e;
    VARS(Vars_Em0e, center)->motiage1 = motiage1;
    center->child = part3;
    e->parent = center;
    motiage1->parent = center;
    part3->parent = center;
    RegistObjWork(4, motiage1);
    RegistObjWork(4, center);
    RegistObjWork(4, part3);
    e->spriteSettings.draw = 0;
    e->groundFxOffsetY = 0;
    e->speed = 0x80;
    e->direction = 0x18;
    e->hitbox = em0e_hitboxes[2];
    e->carryFlags = 1;
    e->linkedEntity = NULL;
    e->action++;
    InitAnimationForceUpdate(e, 3);
}

// Empty: the left end does nothing until a player takes hold of it.
void em0e_type0_nop(Entity *e) {
}

// Left end while a player holds it (motiage): runs the step, or the release step when the player no longer holds it.
void type0_motiage(Entity *e) {
    ObjHippariCheck(e);
    if (playerWork[e->type2].heldObject == 0) {
        e->subAction = 6;
    }
    em0e_type0_motiageStates[e->subAction - 5](e);
}

// Notes in the body's partFlags which player holds the left end and whether that player is pulling. Turning up or down
// lets go.
void motiage0_move(Entity *e) {
    PlayerData *player = &playerWork[e->type2];
    Entity *playerEntity = player->entity;

    if (player->heldObject != 0) {
        VARS(Vars_Em0e, e->parent)->partFlags |= (u8)((e->type2 + 4) & 0xff);
        if (playerEntity->frame != 0) {
            if ((playerEntity->animationState & 2) == 0) {
                player->heldObject = 0;
                playerEntity->iframes = 0xfe;
                playerEntity->knockbackDuration = 2;
                playerEntity->knockbackDirection = (playerEntity->animationState ^ 4) << 2;
                VARS(Vars_Em0e, e->parent)->partFlags &= 0xf0;
            } else if (playerEntity->animationState == 2) {
                VARS(Vars_Em0e, e->parent)->partFlags |= 8;
            }
        }
    } else {
        e->action--;
    }
}

// Goes back one action once the left end is released.
void em0e_type0_actionDec(Entity *e) {
    e->action--;
}

// Runs the handler of the current action of the right end.
void em0e_type1(Entity *e) {
    em0e_type1_actions[e->action](e);
}

// Sets up the invisible right end with its hitbox.
void em0e_type1_init(Entity *e) {
    e->spriteSettings.draw = 0;
    e->groundFxOffsetY = 0;
    e->speed = 0x80;
    e->direction = 8;
    e->hitbox = em0e_hitboxes[3];
    e->carryFlags = 1;
    e->action++;
    InitAnimationForceUpdate(e, 4);
}

// Empty: the right end does nothing until a player takes hold of it.
void em0e_type1_nop(Entity *e) {
}

// Right end while a player holds it: runs the step selected by subAction.
void type1_motiage(Entity *e) {
    ObjHippariCheck(e);
    em0e_type1_motiageStates[e->subAction - 5](e);
}

// The same as motiage0_move for the right end, with the high four bits of partFlags.
void motiage1_move(Entity *e) {
    PlayerData *player = &playerWork[e->type2];
    Entity *playerEntity = player->entity;

    if (player->heldObject != 0) {
        VARS(Vars_Em0e, e->parent)->partFlags |= (u8)(((e->type2 + 4) << 4) & 0xff);
        if (playerEntity->frame != 0) {
            if ((playerEntity->animationState & 2) == 0) {
                player->heldObject = 0;
                playerEntity->iframes = 0xfe;
                playerEntity->knockbackDuration = 2;
                playerEntity->knockbackDirection = (playerEntity->animationState ^ 4) << 2;
                VARS(Vars_Em0e, e->parent)->partFlags &= 0x0f;
            } else if (playerEntity->animationState == 6) {
                VARS(Vars_Em0e, e->parent)->partFlags |= 0x80;
            }
        }
    } else {
        e->action--;
    }
}

// Goes back one action once the right end is released.
void em0e_type2_actionDec(Entity *e) {
    e->action--;
}

// Per-frame update of the body: runs the handler for its condition. Over a pit, water or lava RunEnemyHazard
// handles the frame, and the two ends are removed once the body is no longer drawn.
void em0e_type2(Entity *e) {
    int hazard;

    ApplyEnemyEventFlags(e);
    hazard = EnemyCheckHazard(e);
    if (hazard != 0) {
        RunEnemyHazard(e, hazard);
        if (e->spriteSettings.draw != 0) {
            return;
        }
        PutObjWork(VARS(Vars_Em0e, e)->body0);
        PutObjWork(VARS(Vars_Em0e, e)->motiage1);
        return;
    }
    em0e_type2_actions[GetNextFunction(e)](e);
}

// Normal condition of the body: runs its action, then puts both ends on its position unless both are held, and clears
// partFlags for the next frame.
void type2_normal(Entity *e) {
    Vars_Em0e *vars;
    s32 y;

    em0e_type2_normalActions[e->action](e);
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
            e->hitbox = em0e_hitboxes[1];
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

    KnockbackMove(e);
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
    e->hitbox = em0e_hitboxes[0];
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
        e->hitbox = em0e_hitboxes[0];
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
            e->x.HALF.HI += em0e_piyoriSway[vars->timeout & 3];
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
