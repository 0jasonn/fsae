#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em03.h"
#include "actor/enemy/em05.h"

// Actor em05: em05_damage, em05_stop, em05_init, em05_move0, em05_jump0, em05_land, em05_move1, em05_jump1,
// em05_press, em05_move2, em05_nage, em05DirChange, em0d_die, Em0d, Em06, em06_normal, em06_knockback, em06_init,
// em06_move, em07_main, em07_normal, em07_damage, em07_init, em07_moveInit, em07_move, em07_tame, em07_jump,
// em07_land, em07_vanish, em07_hide, em07_appear, em07_div, em08_main, em08_normal, em08_damage, em08_buttobi,
// em08_init, em08_move, em08_lift, em08_lift_init, em08_lift_move, em08_lift_throw, em08_lift_end, em08_piyori,
// em08_jump, em08_dush, explodeSet.

// Actor field of em05 at 0x7c, past the shared Entity fields: the pose id kept while the boss is hit
typedef struct Vars_em05Damage {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 savedHitType;
} Vars_em05Damage;

extern const EntityFunc em05_actions[];

// em05_damage (0x02038ce8): hit reaction of the em05 boss; the knockback table is em05_actions
void em05_damage(Entity *e) {
    if (e->confusedTime != 0) {
        if (e->action == 2 || (e->type != 3 && e->action == 4)) {
            e->action++;
            e->timer = 0;
        }
        VARS(Vars_em05Damage, e)->savedHitType = e->hitType;
        e->hitType = 6;
    }
    if (e->subAction == 0xff) {
        e->action = 2;
        e->subAction = 0;
        e->zVelocity = 0x18000;
        e->speed = 0x100;
        e->direction = e->knockbackDirection;
        e->hitType = 6;
        InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
        EnqueueSFX(0x31);
        return;
    }
    GenericKnockback(e, em05_actions);
}

void em05_stop(Entity *e) {
    func_02084f54(e);
    if (e->confusedTime == 0) {
        e->hitType = V(e)->savedHitType;
    }
}

void em05_init(Entity *e) {
    if (e->type != 0) {
        e->hitType = 9;
    }
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 6;
    V(e)->initHealth = e->health;
    e->hitbox = em05_hitbox;
    if (e->type == 3) {
        e->subtimer = (Random() & 0x7f) + 0x40;
    }
    e->action++;
    e->timer = 1;
    e->animationState = 0;
    InitAnimationForceUpdate(e, 0);
    em05DirChange(e);
}

void em05_move0(Entity *e) {
    if (--e->timer == 0) {
        e->timer = (Random() & 0x1c) + 0x1e;
        em05DirChange(e);
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

void em05_jump0(Entity *e) {
    ProcessMovement2(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1100) != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, e->animationState + 6);
}

void em05_land(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 1;
    e->timer = 1;
    e->animationState = 0;
    e->speed = 0x80;
    e->statusFlags &= 0xef;
    e->hitType = 9;
    InitAnimationForceUpdate(e, 0);
}

// em05_move1 (0x02038f3c): em05 walks in one direction for a while, then turns to a target found by FindTargetInRange
void em05_move1(Entity *e) {
    Entity *target;
    u8 facing;

    target = 0;
    if (e->subtimer != 0) {
        e->subtimer--;
    } else {
        target = FindTargetInRange(e, 0x40, 0x30);
    }
    if (target != 0) {
        e->action = 4;
        e->direction = GetFacingDirection(e, target);
        e->zVelocity = 0x1c000;
        e->speed = 0x180;
        e->statusFlags = e->statusFlags | 0x10;
        e->hitType = 6;
        facing = EmCharDir2(e->direction);
        if (facing != 0xff) {
            e->animationState = facing;
        }
        InitAnimationForceUpdate(e, (u8)(e->animationState + 4));
        EnqueueSFX(0x31);
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        e->timer = (Random() & 0x1c) + 0x1e;
        em05DirChange(e);
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

void em05_jump1(Entity *e) {
    ProcessMovement2(e);
    UpdateGravity(e, 0x1400);
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    e->timer = 0xc;
    InitAnimationForceUpdate(e, e->animationState + 8);
}

void em05_press(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (UpdateGravity(e, 0x28000) != 0) {
        return;
    }
    e->action = 3;
    e->subtimer = 0x10;
    InitAnimationForceUpdate(e, e->animationState + 0xa);
    EnqueueSFX(0x5e);
}

void em05_move2(Entity *e) {
    if (e->subtimer != 0) {
        e->subtimer--;
        if (e->subtimer == 0) {
            e->action = 4;
            e->timer = 0x20;
            e->subtimer = 0;
            e->hitType = 6;
            InitAnimationForceUpdate(e, 0xc);
            return;
        }
    }
    if (--e->timer == 0) {
        e->timer = (Random() & 0x1c) + 0x1e;
        em05DirChange(e);
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

void em05_nage(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        if (e->child != NULL) {
            return;
        }
        e->child = FindTargetInRange(e, e->timer, e->timer);
        e->subtimer++;
        if ((e->subtimer & 3) == 0) {
            e->timer += 0x20;
        }
        return;
    }
    if (e->frame == 2) {
        e->frame = 0;
        Entity *projectile = GetTamaWork(0);
        if (projectile != NULL) {
            projectile->direction = Random() & 0x1f;
            if (e->child != NULL) {
                projectile->direction = GetFacingDirection(e, e->child);
            } else {
                projectile->direction = Random() & 0x1f;
            }
            if (e->objId != 5) {
                projectile->type = 1;
            }
            ObjPosCopy(e, projectile);
            EnqueueSFX(0xc);
        }
        e->child = NULL;
        return;
    }
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 1;
    e->timer = 1;
    e->subtimer = (Random() & 0x7f) + 0x40;
    e->animationState = 0;
    e->hitType = 9;
    InitAnimationForceUpdate(e, 0);
}

void em05DirChange(Entity *e) {
    u8 direction = Random() & 0x1f;
    e->direction = direction;
    u8 newAnim = EmCharDir2(direction);
    if (newAnim == 0xff || newAnim == e->animationState) {
        return;
    }
    e->animationState = newAnim;
    InitAnimationForceUpdate(e, newAnim);
}

void em0d_die(Entity *e) {
    switch (VB(e)->jumpPhase) {
    case 0:
        if (UpdateGravity(e, 0x20000) != 0) {
            return;
        }
        e->confusedTime = 0;
        VB(e)->jumpPhase++;
        VB(e)->jumpTimer = 0x1e0;
        e->statusFlags |= 0x80;
        e->hitType = 0x44;
        InitAnimationForceUpdate(e, 2);
        EnqueueSFX(0x16);
        break;
    case 1:
        UpdateAnimationSingleFrame(e);
        VB(e)->jumpTimer--;
        if (VB(e)->jumpTimer == 0) {
            VB(e)->jumpPhase++;
            InitAnimationForceUpdate(e, 3);
            break;
        }
        if (VB(e)->jumpTimer < 0x3c) {
            e->x.HALF.HI += em0d_dieSway[VB(e)->jumpTimer & 3];
        }
        break;
    case 2:
        UpdateAnimationSingleFrame(e);
        if ((e->frame & 0x80) == 0) {
            break;
        }
        VB(e)->jumpPhase = 0;
        e->action = 1;
        e->timer = 1;
        e->subtimer = 0x10;
        e->speed = 0x80;
        e->animationState = 0;
        e->hitType = 6;
        e->health = VB(e)->healthBackup;
        InitAnimationForceUpdate(e, 0);
        break;
    }
}

void Em0d(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        func_02084700(e);
    }
    Entity *hitResult = func_020849c8(e);
    if (hitResult != 0) {
        func_02084ab8(e, hitResult);
    } else {
        em0d_noContactActions[GetNextFunction(e)](e);
    }
}

void Em06(Entity *e) {
    func_02084700(e);
    em06_actions[GetNextFunction(e)](e);
    ResolveCollisionLayer(e);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 1;
}

void em06_normal(Entity *e) {
    em06_normalActions[e->action](e);
}

void em06_knockback(Entity *e) {
    GenericKnockback(e, em06_actions);
}

void em06_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->hitbox = em06_hitbox;
    e->action++;
    e->direction = Random() & 0x1f;
    InitAnimationForceUpdate(e, 0);
}

void em06_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->direction = Random() & 0x1f;
        InitAnimationForceUpdate(e, 0);
    } else {
        ProcessMovement1Reflect(e);
    }
    e->z.HALF.HI = em06_heightByFrame[e->frame];
}

void em07_main(Entity *e) {
    EnemyFunctionHandler(e, em07_actions);
}

void em07_normal(Entity *e) {
    em07_normalActions[e->action](e);
}

void em07_damage(Entity *e) {
    if (e->health != 0 && VB(e)->lastHealth != e->health) {
        e->action = 9;
        return;
    }
    GenericKnockback(e, em07_actions);
}

void em07_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em07_hitbox;
    VB(e)->lastHealth = e->health;
    InitAnimationForceUpdate(e, 0);
    e->action++;
    e->child = playerWork[0].entity;
    VB(e)->target = EmGetAimPl();
    e->direction = GetFacingDirection(e, VB(e)->target);
}

void em07_moveInit(Entity *e) {
    e->action++;
    e->timer = (Random() & 0x30) + 0x20;
    InitAnimationForceUpdate(e, 0);
}

void em07_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    switch (em07_moveChoices[Random() & 7]) {
    case 0:
        e->timer = (Random() & 0x30) + 0x20;
        return;
    case 1:
        e->action++;
        InitAnimationForceUpdate(e, 1);
        return;
    default:
        e->action = 6;
        InitAnimationForceUpdate(e, 4);
        return;
    }
}

void em07_tame(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    e->zVelocity = 0x12000;
    e->z.HALF.HI = -8;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        u8 playerIndex = *Knife_Single_SinglePlay_GetInstance();
        VB(e)->target = playerWork[playerIndex].entity;
    }
    e->direction = GetDirectionToEntity(e, VB(e)->target);
    InitAnimationForceUpdate(e, 2);
    EnqueueSFX(0x31);
}

void em07_jump(Entity *e) {
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, 3);
}

void em07_land(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    if (Random() & 1) {
        e->action = 1;
        return;
    }
    e->action = 3;
    InitAnimationForceUpdate(e, 1);
}

void em07_vanish(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        e->frame = 0;
        e->statusFlags &= 0x7f;
        return;
    }
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action++;
    e->timer = (Random() & 0x70) + 0x1e;
    e->spriteSettings.draw = 0;
}

void em07_hide(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action++;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, 5);
}

void em07_appear(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 1) {
        e->frame = 0;
        e->statusFlags |= 0x80;
        return;
    }
    if ((e->frame & 0x80) == 0) {
        return;
    }
    e->action = 1;
    InitAnimationForceUpdate(e, 0);
}

void em07_div(Entity *e) {
    s8 count = 0;
    Entity *pieceA = GetEnemyWork(3);
    if (pieceA != NULL) {
        pieceA->z.HALF.HI = 0;
        pieceA->iframes = 0xf0;
        count++;
    }
    Entity *pieceB = GetEnemyWork(3);
    if (pieceB != NULL) {
        pieceB->z.HALF.HI = 0;
        pieceB->iframes = 0xf0;
        count++;
    }
    EmDivPosSet(e, pieceA, pieceB);
    if (count == 2) {
        pieceA->parent = pieceB;
        pieceA->type2 = 1;
        pieceB->parent = pieceA;
        pieceB->type2 = 1;
    }
    if (e->linkedEntity != NULL) {
        VARS(Vars_Target, e->linkedEntity)->pieceCount += (u16)count;
    }
    Entity *fx = GetSetWork(0xf, 2, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
    }
    PutObjWork(e);
}

void em08_main(Entity *e) {
    EnemyFunctionHandler(e, em08_actions);
}

void em08_normal(Entity *e) {
    em08_normalActions[e->action](e);
    if (VB(e)->dyingTimer == 0) {
        return;
    }
    VB(e)->dyingTimer--;
    if (VB(e)->dyingTimer == 0) {
        explodeSet(e);
        return;
    }
    if (VB(e)->dyingTimer >= 0x3c) {
        return;
    }
    if ((VB(e)->dyingTimer & 1) == 0) {
        return;
    }
    if (e->spriteSettings.palette == e->spriteSettings.basePalette) {
        e->spriteSettings.palette = 0xe;
    } else {
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    }
}

void em08_damage(Entity *e) {
    switch (e->contactFlags & 0x7f) {
    case 0x16:
        explodeSet(e);
        return;
    case 1:
    case 2:
    case 3: {
        u8 animOffset = e->animationState - 4;
        if (animOffset < 2) {
            return;
        }
        u8 tableIndex = ((e->knockbackDirection + 4) & 0x18) >> 3;
        ReflectDirection(e, em08_hitParams[tableIndex]);
        if (e->action < 5) {
            em08_seqSet(e, 0);
        } else {
            em08_seqSet(e, 2);
        }
        return;
    }
    case 0x36:
        tenka(e);
        return;
    case 0:
        break;
    default:
        if (e->action == 1) {
            e->zVelocity = 0x16000;
            VB(e)->launchTimer = 0x1e0;
            piyoriSet(e);
        }
        break;
    }
    GenericKnockback(e, em08_actions);
}

void em08_buttobi(Entity *e) {
    searchCandle(e);
    func_02084788(e);
}

void em08_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em08_hitbox;
    e->action++;
    e->timer = 1;
    e->animationState = 0;
    VB(e)->flashTimer = 1;
    e->carryFlags = 0;
    InitAnimationForceUpdate(e, 0);
}

void em08_move(Entity *e) {
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        e->timer = 0x1e;
        e->direction = (Random() & 0x18) + 4;
        em08_seqSet(e, 0);
    }
    ProcessMovement0(e);
}

void em08_lift(Entity *e) {
    em08_liftActions[e->subAction](e);
    purupuru(e);
}

void em08_lift_init(Entity *e) {
    e->subAction = 1;
    e->collisionMask = 0x3100;
    Entity *player = playerWork[e->type2].entity;
    VB(e)->mirroredAnim = player->animationState;
    VB(e)->poseLatched = 0;
    e->groundFxOffsetY = 0;
}

void em08_lift_move(Entity *e) {
    Entity *player = playerWork[e->type2].entity;
    if (((VB(e)->mirroredAnim ^ player->animationState) & 4) == 0) {
        return;
    }
    u8 ownAnim = e->animationState;
    VB(e)->mirroredAnim = player->animationState;
    e->animationState = ownAnim ^ 1;
    InitAnimationForceUpdate(e, e->animationState);
}

void em08_lift_throw(Entity *e) {
    e->groundFxOffsetY = 2;
    if (VB(e)->poseLatched == 0) {
        VB(e)->poseLatched = 1;
        Entity *player = playerWork[e->type2].entity;
        e->wallFlags = *(const u16 *)(em08_throwParams + (player->animationState & ~1));
    }
    searchCandle(e);
}

void em08_lift_end(Entity *e) {
    piyoriSet(e);
    e->carryFlags = 0;
}

void em08_piyori(Entity *e) {
    GravityUpdate(e, 0x2000);
    if (purupuru(e) == 0) {
        return;
    }
    RegisterCarryEntity(e);
}

void em08_jump(Entity *e) {
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 1;
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    e->action = 5;
    e->spriteSettings.drawList = 2;
    e->spriteSettings.oamPriority = 2;
    e->speed = 0x200;
    e->direction = (Random() & 0x18) + 4;
    em08_seqSet(e, 2);
}

void em08_dush(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (ProcessMovement0Reflect(e) != 0) {
        em08_seqSet(e, 2);
    }
    if (--VB(e)->flashTimer != 0) {
        return;
    }
    VB(e)->flashTimer = 0x1e;
    EnqueueSFX(0x53);
}

void explodeSet(Entity *e) {
    Entity *fx = GetSetWork(0x20, 0xff, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
    }
    PutObjWork(e);
}
