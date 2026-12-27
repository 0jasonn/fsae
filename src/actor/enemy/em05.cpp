#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em03.h"
#include "actor/enemy/em05.h"

// Actors em05 to em08 and em0d.
//
// - em05: walks around; by type it can also hop, jump and press down on a player, or throw projectiles.
// - em0d: uses the em05 handlers, but when beaten it collapses and later gets up again (em0d_die).
// - em06: flies around with a height that follows its animation.
// - em07: walks, jumps at a player, can vanish, and splits into two em03 when hurt.
// - em08: walks, explodes after being lit, can be dazed and carried, and dashes around.

// Actor field of em05 at 0x7c, past the shared Entity fields: the pose id kept while the boss is hit
typedef struct Vars_em05Damage {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 savedHitType;
} Vars_em05Damage;

extern const EntityFunc em05_actions[];

// Damage handler of em05. While stunned it ends a running jump and replaces hitType by 6 (the old value is saved). When
// subAction is 0xff it hops away from the hit (action 2), otherwise the shared knockback runs.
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

// Stun handler: runs the shared stun code and restores the saved hitType when the stun is over.
void em05_stop(Entity *e) {
    GenericConfused(e);
    if (e->confusedTime == 0) {
        e->hitType = V(e)->savedHitType;
    }
}

// Sets up picture and hitbox, remembers the spawn health, gives type 3 a random delay before its first throw and picks
// a first direction.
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

// Walks, choosing a new random direction every 30 to 58 frames.
void em05_move0(Entity *e) {
    if (--e->timer == 0) {
        e->timer = (Random() & 0x1c) + 0x1e;
        em05DirChange(e);
    }
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
}

// Hops until it lands, then starts the landing animation.
void em05_jump0(Entity *e) {
    ProcessMovement2(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1100) != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, e->animationState + 6);
}

// Waits for the landing animation to end, then walks again.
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

// Jumps at the target; when the animation ends it hangs for 12 frames before pressing down.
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

// Waits out the timer, drops fast, and on landing plays the landing animation with its sound.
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

// Walks like em05_move0; when subtimer runs out it stops and starts to throw.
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

// Throwing (nage). Animation frame 1 looks for a player in range (the range grows by 0x20 every 4 tries), frame 2
// throws a projectile at that player or in a random direction, and the end of the animation returns to walking.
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

// Picks a random direction and switches the animation when it faces another side.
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

// Dead handler of em0d: falls down, lies for 480 frames (shaking in the last 60), then gets up with its spawn health.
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

// Per-frame update of em0d: like em03 it uses EnemyCheckHazard and RunEnemyHazard, otherwise it runs the handler for the
// enemy's condition (em0d_noHazardActions).
void Em0d(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    int hazard = EnemyCheckHazard(e);
    if (hazard != 0) {
        RunEnemyHazard(e, hazard);
    } else {
        em0d_noHazardActions[GetNextFunction(e)](e);
    }
}

// Per-frame update: runs the handler for the enemy's condition, then settles the collision layer and the draw order.
void Em06(Entity *e) {
    ApplyEnemyEventFlags(e);
    em06_actions[GetNextFunction(e)](e);
    ResolveCollisionLayer(e);
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 1;
}

// Normal condition: runs the handler of the current action.
void em06_normal(Entity *e) {
    em06_normalActions[e->action](e);
}

// Damage handler: only the shared knockback.
void em06_knockback(Entity *e) {
    GenericKnockback(e, em06_actions);
}

// Sets up picture and hitbox and picks a random direction.
void em06_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->hitbox = em06_hitbox;
    e->action++;
    e->direction = Random() & 0x1f;
    InitAnimationForceUpdate(e, 0);
}

// Flies, bouncing off walls, with a new random direction each time the animation ends. The height comes from the
// animation frame.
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

// Per-frame update: runs the handler for the enemy's condition (em07_actions).
void em07_main(Entity *e) {
    EnemyFunctionHandler(e, em07_actions);
}

// Normal condition: runs the handler of the current action.
void em07_normal(Entity *e) {
    em07_normalActions[e->action](e);
}

// Damage handler: if the enemy is still alive but lost health, it splits (action 9), otherwise the shared knockback
// runs.
void em07_damage(Entity *e) {
    if (e->health != 0 && VB(e)->lastHealth != e->health) {
        e->action = 9;
        return;
    }
    GenericKnockback(e, em07_actions);
}

// Sets up picture and hitbox, remembers the health and picks a player as target.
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

// Starts a walk of 32 to 80 frames.
void em07_moveInit(Entity *e) {
    e->action++;
    e->timer = (Random() & 0x30) + 0x20;
    InitAnimationForceUpdate(e, 0);
}

// Walks; when the timer runs out, picks by em07_moveChoices whether to walk on, jump or vanish.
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

// Crouches, then jumps towards the target (in single player mode the controlled player).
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

// Moves through the air until it lands.
void em07_jump(Entity *e) {
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    e->action++;
    InitAnimationForceUpdate(e, 3);
}

// After the landing animation it either walks again or jumps once more.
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

// Plays the vanishing animation (no hits from frame 1 on), then stays hidden for 30 to 142 frames.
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

// Waits while hidden, then starts the appear animation.
void em07_hide(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action++;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, 5);
}

// Plays the appear animation, switching hits back on at frame 1, then walks again.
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

// Splits into two em03 that are partners of each other, adds them to the spawner's count, spawns an effect and removes
// itself.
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

// Per-frame update: runs the handler for the enemy's condition (em08_actions).
void em08_main(Entity *e) {
    EnemyFunctionHandler(e, em08_actions);
}

// Runs the current action, then the fuse: while dyingTimer runs it flashes in the last 60 frames and at 0 it explodes.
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

// Damage handler by the kind of contact: 0x16 explodes it, 1 to 3 only turn it away (not in animation states 4 and 5),
// 0x36 lights it (tenka). Other hits also daze it while it is walking, then the shared knockback runs.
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

// Knockback: looks for a candle nearby (searchCandle) while being thrown back.
void em08_buttobi(Entity *e) {
    searchCandle(e);
    KnockbackMove(e);
}

// Sets up picture and hitbox.
void em08_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 2;
    e->hitbox = em08_hitbox;
    e->action++;
    e->timer = 1;
    e->animationState = 0;
    VB(e)->soundTimer = 1;
    e->carryFlags = 0;
    InitAnimationForceUpdate(e, 0);
}

// Walks on the ground and takes a new diagonal direction every 30 frames.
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

// Carried state: runs the handler of the current step (subAction) and the shaking (purupuru).
void em08_lift(Entity *e) {
    em08_liftActions[e->subAction](e);
    purupuru(e);
}

// First carried step: sets the collision mask of a carried object and notes which way the carrier faces.
void em08_lift_init(Entity *e) {
    e->subAction = 1;
    e->collisionMask = 0x3100;
    Entity *player = playerWork[e->type2].entity;
    VB(e)->mirroredAnim = player->animationState;
    VB(e)->poseLatched = 0;
    e->groundFxOffsetY = 0;
}

// Switches to the other animation when the carrier turns to another side.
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

// Thrown step: on the first frame takes the wall flags for the carrier's direction from em08_throwParams, then looks
// for a candle.
void em08_lift_throw(Entity *e) {
    e->groundFxOffsetY = 2;
    if (VB(e)->poseLatched == 0) {
        VB(e)->poseLatched = 1;
        Entity *player = playerWork[e->type2].entity;
        e->wallFlags = *(const u16 *)(em08_throwParams + (player->animationState & ~1));
    }
    searchCandle(e);
}

// The throw is over: becomes dazed again.
void em08_lift_end(Entity *e) {
    piyoriSet(e);
    e->carryFlags = 0;
}

// Dazed: falls to the ground and shakes (purupuru); while purupuru returns nonzero it can be picked up.
void em08_piyori(Entity *e) {
    GravityUpdate(e, 0x2000);
    if (purupuru(e) == 0) {
        return;
    }
    RegisterCarryEntity(e);
}

// Waits to come down, then starts to dash in a diagonal direction.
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

// Dashes, bouncing off walls, with a sound every 30 frames.
void em08_dush(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (ProcessMovement0Reflect(e) != 0) {
        em08_seqSet(e, 2);
    }
    if (--VB(e)->soundTimer != 0) {
        return;
    }
    VB(e)->soundTimer = 0x1e;
    EnqueueSFX(0x53);
}

// Spawns the explosion at the enemy's position and removes the enemy.
void explodeSet(Entity *e) {
    Entity *fx = GetSetWork(0x20, 0xff, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
    }
    PutObjWork(e);
}
