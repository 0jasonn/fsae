#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "actor/enemy/em00.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "actor/enemy/em0e.h"

// Actor em0e, first part: an enemy that players grab at its two ends and pull apart. It is made of four objects: the
// left end (type 0), the right end (type 1), the body (type 2) and the stretching middle (type 3). Here are the two
// ends and the per-frame code of the body.

// Main of em0e: runs the handler of the entity's type.
void Em0e(Entity *e) {
    em0e_typeActions[e->type](e);
}

// State handler of the type 0 variant: runs the handler of the current action.
void em0e_type0(Entity *e) {
    em0e_type0Actions[e->action](e);
}

extern u32 em0e_template[];
extern EntityFunc em0e_type0_motiageStates[];
extern EntityFunc em0e_type1_actions[];
extern EntityFunc em0e_type1_motiageStates[];
extern EntityFunc em0e_type2_normalActions[];
extern EntityFunc em0e_type2_actions[];
extern u8 em0e_dieSpawnTypes[];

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
    e->hitbox = (const void *)em0e_template[40];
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
    e->hitbox = (const void *)((u32 *)em0e_template)[41];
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
