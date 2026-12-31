#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em03.h"
#include "actor/enemy/em05.h"
#include "actor/enemy/em09.h"
#include "engine/player.h"

void em08_normal(Entity *e);
void em08_damage(Entity *e);
void em08_buttobi(Entity *e);
void em08_init(Entity *e);
void em08_move(Entity *e);
void em08_lift(Entity *e);
void em08_piyori(Entity *e);
void em08_jump(Entity *e);
void em08_dush(Entity *e);
void em08_lift_init(Entity *e);
void em08_lift_move(Entity *e);
void em08_lift_throw(Entity *e);
void em08_lift_end(Entity *e);

static const u8 em08_throwParams[] = {0xe, 0, 0, 0xe0, 0xe0, 0, 0, 0xe};
static const u16 em08_hitParams[] = {0xe0, 0xe00, 0xe, 0xe000};
static const EntityFunc em08_actions[] = {em08_normal, em08_damage, em08_buttobi, EmDie, GenericConfused, EnemyVanish};
static const u8 em08_hitbox[] = {0, 0, 4, 1, 1, 4, 4, 4};
static const EntityFunc em08_normalActions[] = {em08_init, em08_move, em08_lift, em08_piyori, em08_jump, em08_dush};
static const s8 em08_purupuruSway[] = {-1, 1, 1, -1};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em08_anim0[] = {0, 9, 0, 0x40, 1, 9, 0, 0x40, 2, 9, 0, 0x40, 3, 9, 0, 0xc0, 0x10, 0};
static const u8 em08_anim1[] = {0, 9, 1, 0x40, 1, 9, 1, 0x40, 2, 9, 1, 0x40, 3, 9, 1, 0xc0, 0x10, 0};
static const u8 em08_anim2[] = {4, 5, 0, 0x40, 5, 5, 0, 0x40, 6, 5, 0, 0x40, 7, 5, 0, 0xc0, 0x10, 0};
static const u8 em08_anim3[] = {4, 5, 1, 0x40, 5, 5, 1, 0x40, 6, 5, 1, 0x40, 7, 5, 1, 0xc0, 0x10, 0};
static const u8 em08_anim4[] = {8, 255, 0, 0x80, 4, 0};
static const u8 em08_anim5[] = {8, 255, 1, 0x80, 4, 0};

static const EntityFunc em08_liftActions[] = {
    em08_lift_init, em08_lift_move, em08_lift_throw, em08_lift_end, PutObjWork,
};
extern const u8 *const em08_anims[] = {em08_anim0, em08_anim1, em08_anim2, em08_anim3, em08_anim4, em08_anim5};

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

// SeqSet: sets the animation state and restarts the animation. Facing above 0x10 uses the sequence itself,
// otherwise the one after it (animation pairs).
void em08_seqSet(Entity *e, u8 seq) {
    if (e->direction > 0x10) {
        if (e->animationState == seq) return;
        e->animationState = seq;
        InitAnimationForceUpdate(e, e->animationState);
    } else {
        int next = seq + 1;
        if (e->animationState == next) return;
        e->animationState = next;
        InitAnimationForceUpdate(e, e->animationState);
    }
}

// Lights the fuse of em08 (tenka, ignition): it hops up, dashes, and explodes after 240 frames.
void tenka(Entity *e) {
    e->action = 4;
    e->iframes = 0xfc;
    VBD(e)->dying = 1;
    e->hitType = 0x11;
    e->zVelocity = 0x20000;
    e->collisionMask = 0x21ff;
    VBD(e)->dyingTimer = 0xf0;
    em08_seqSet(e, 2);
    EnqueueSFX(0x2a);
}

// Lights the fuse when the wall it touches is a cell of kind 0x10e, checked on the sides given by wallFlags.
void searchCandle(Entity *e) {
    int probeA; // tile codes at the two probe points; 0x10e makes the actor call tenka
    int probeB;
    if (VBD(e)->dying != 0) {
        return;
    }
    if (e->wallFlags & 0xe) {
        probeA = GetCellKindRelativeToEntity(e, 2, -6);
        probeB = GetCellKindRelativeToEntity(e, -2, -6);
        if (probeA == 0x10e || probeB == 0x10e) {
            tenka(e);
            return;
        }
    } else if (e->wallFlags & 0xe0) {
        probeA = GetCellKindRelativeToEntity(e, 2, 6);
        probeB = GetCellKindRelativeToEntity(e, -2, 6);
        if (probeA == 0x10e || probeB == 0x10e) {
            tenka(e);
            return;
        }
    }
    if (e->wallFlags & 0xe000) {
        probeA = GetCellKindRelativeToEntity(e, 8, 2);
        probeB = GetCellKindRelativeToEntity(e, 8, -2);
        if (probeA == 0x10e || probeB == 0x10e) {
            tenka(e);
        }
        return;
    }
    if (e->wallFlags & 0xe00) {
        probeA = GetCellKindRelativeToEntity(e, -8, 2);
        probeB = GetCellKindRelativeToEntity(e, -8, -2);
        if (probeA == 0x10e || probeB == 0x10e) {
            tenka(e);
        }
    }
}

// Counts down launchTimer while em08 is dazed, shaking it during the last 60 frames. At 0 it gets up and walks again
// and returns 0, otherwise returns 1. A carried enemy stays dazed while the carrier is in a jump.
int purupuru(Entity *e) {
    VBL(e)->launchTimer--;
    if (VBL(e)->launchTimer == 0) {
        if (e->action == 2 && playerWork[e->type2].jumpStatus != 0) {
            VBL(e)->launchTimer = 4;
        } else {
            e->action = 1;
            e->timer = 1;
            e->carryFlags = 0;
            e->iframes = 0xfc;
            e->attackKnockback = 0xc;
            e->hitType = 0x10;
            e->collisionMask = 0x31ff;
            em08_seqSet(e, 0);
            e->groundFxOffsetY = 2;
            return 0;
        }
    } else {
        if (VBL(e)->launchTimer == 0x3c) {
            e->carryFlags = 2;
        }
        if (VBL(e)->launchTimer < 0x3c && (VBL(e)->launchTimer & 1) != 0) {
            e->x.HALF.HI += em08_purupuruSway[(VBL(e)->launchTimer & 6) >> 1];
        }
    }
    return 1;
}

// Puts em08 in the dazed state (piyori).
void piyoriSet(Entity *e) {
    e->action = 3;
    e->attackKnockback = 3;
    e->hitType = 0x47;
    e->collisionMask = 0x31ff;
    em08_seqSet(e, 4);
    e->groundFxOffsetY = 2;
}
