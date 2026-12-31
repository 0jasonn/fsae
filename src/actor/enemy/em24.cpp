#include "engine/functions.h"
#include "global.h"
#include "engine/frame_counter.h"
#include "actor/enemy/em24.h"

// Actor em24: a sword carrier (the sword is a second object, tama 9) that patrols, looks around, closes in on a player
// and lunges. Actor em25 is an archer: it patrols like em24, then keeps its distance from a player and shoots arrows
// (tama 8).

void em24_init(Entity *e);
void em24_wait(Entity *e);
void em24_move(Entity *e);
void em24_fugofugo(Entity *e);
void em24_normal(Entity *e);
void em24_damage(Entity *e);

static const EntityFunc em25_stateTable[] = {
    em24_init, em24_wait, em24_move, em24_fugofugo, em25_aimInit, em25_aimMove,
};
static const u8 em24_swordHitbox5[] = {0x14, 0xfe, 0, 0, 0, 0, 4, 2};
static const s8 em24_arrowOffsets[] = {-6, -12, 22, -6, 6, 4, -22, -6};
static const u8 em24_swordHitbox9[] = {5, 10, 0, 0, 0, 0, 2, 4};
static const u8 em24_swordHitbox8[] = {7, 8, 0, 0, 0, 0, 2, 4};
static const u8 em24_swordHitbox4[] = {12, 0, 0, 0, 0, 0, 4, 2};
static const u8 em24_swordHitbox15[] = {0xe8, 0xf6, 0, 0, 0, 0, 6, 2};
static const u8 em24_swordHitbox3[] = {0xfd, 0xeb, 0, 0, 0, 0, 2, 4};
static const u8 em24_swordHitbox6[] = {8, 0, 0, 0, 0, 0, 4, 2};
// State handlers used by EnemyFunctionHandler
static const EntityFunc em24_actions[] = {em24_normal, em24_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};
static const u8 em24_swordHitbox13[] = {0xec, 0xfe, 0, 0, 0, 0, 4, 2};
static const u8 em24_swordHitbox7[] = {0x18, 0xf6, 0, 0, 0, 0, 6, 2};
static const u8 em24_swordHitbox2[] = {0xfc, 0xf3, 0, 0, 0, 0, 2, 4};
static const u8 em24_swordHitbox14[] = {0xf8, 0, 0, 0, 0, 0, 4, 2};
static const u8 em24_swordHitbox10[] = {7, 7, 0, 0, 0, 0, 2, 4};
static const u8 em24_swordHitbox11[] = {5, 8, 0, 0, 0, 0, 2, 4};
static const EntityFunc em25_actions[] = {em25_normal, em25_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em24_anim3[] = {1, 255, 0, 0x80};
static const u8 em24_anim4[] = {11, 15, 0, 0x41, 12, 15, 0, 0x40, 13, 15, 0, 0x42, 14, 15, 0, 0xc0, 0x10, 0};
static const u8 em24_anim1[] = {1, 255, 1, 0x80};
static const u8 em24_anim2[] = {0, 255, 0, 0x80};
static const u8 em24_anim22[] = {15, 15, 0, 0x40, 16, 15, 0, 0x41, 17, 15, 0, 0x40, 18, 15, 0, 0xc0, 0x10, 0};
static const u8 em24_anim5[] = {7, 15, 1, 0x41, 8, 15, 1, 0x40, 9, 15, 1, 0x42, 10, 15, 1, 0xc0, 0x10, 0};
static const u8 em24_anim6[] = {3, 15, 0, 0x41, 4, 15, 0, 0x40, 5, 15, 0, 0x42, 6, 15, 0, 0xc0, 0x10, 0};
static const u8 em24_anim7[] = {7, 15, 0, 0x41, 8, 15, 0, 0x40, 9, 15, 0, 0x42, 10, 15, 0, 0xc0, 0x10, 0};
static const u8 em24_anim8[] = {23, 6, 0, 0x43, 24, 6, 0, 0x43, 25, 6, 0, 0x43, 26, 6, 0, 0xc3, 0x10, 0};
static const u8 em24_anim9[] = {19, 6, 1, 0x43, 20, 6, 1, 0x43, 21, 6, 1, 0x43, 22, 6, 1, 0xc3, 0x10, 0};
static const u8 em24_anim10[] = {15, 6, 0, 0x43, 16, 6, 0, 0x43, 17, 6, 0, 0x43, 18, 6, 0, 0xc3, 0x10, 0};
static const u8 em24_anim11[] = {19, 6, 0, 0x43, 20, 6, 0, 0x43, 21, 6, 0, 0x43, 22, 6, 0, 0xc3, 0x10, 0};
static const u8 em24_anim12[] = {
    2, 15, 0, 0, 31, 8, 0, 0, 2, 8, 0, 0, 31, 8, 0, 0, 2, 8, 0, 0, 2, 15, 0, 0x20,
    31, 8, 0, 0x20, 2, 8, 0, 0x20, 31, 8, 0, 0x20, 2, 8, 0, 0x20, 2, 255, 0, 0x80,
};
static const u8 em24_anim13[] = {
    29, 15, 1, 0, 30, 8, 1, 0, 29, 8, 1, 0, 30, 8, 1, 0, 29, 8, 1, 0, 29, 15, 1, 0x20,
    30, 8, 1, 0x20, 29, 8, 1, 0x20, 30, 8, 1, 4, 29, 8, 1, 0x20, 29, 255, 1, 0x80,
};
static const u8 em24_anim23[] = {19, 15, 0, 0x40, 20, 15, 0, 0x40, 21, 15, 0, 0x41, 22, 15, 0, 0xc0, 0x10, 0};
static const u8 em24_anim14[] = {
    27, 15, 0, 0, 28, 8, 0, 0, 27, 8, 0, 0, 28, 8, 0, 0, 27, 8, 0, 0, 27, 15, 0, 0x20,
    28, 8, 0, 0x20, 27, 8, 0, 0x20, 28, 8, 0, 0x20, 27, 8, 0, 0x20, 27, 255, 0, 0x80,
};
static const u8 em24_anim15[] = {
    29, 15, 0, 0, 30, 8, 0, 0, 29, 8, 0, 0, 30, 8, 0, 0, 29, 8, 0, 0, 29, 15, 0, 0x20,
    30, 8, 0, 0x20, 29, 8, 0, 0x20, 30, 8, 0, 0x20, 29, 8, 0, 0x20, 29, 255, 0, 0x80,
};
static const u8 em24_anim16[] = {13, 32, 0, 0x42, 25, 16, 0, 0x63, 25, 8, 0, 0x43, 25, 255, 0, 0xc3};
static const u8 em24_anim17[] = {9, 32, 1, 0x42, 21, 16, 1, 0x63, 21, 8, 1, 0x43, 21, 255, 1, 0xc3};
static const u8 em24_anim18[] = {5, 32, 0, 0x42, 17, 16, 0, 0x63, 17, 8, 0, 0x43, 17, 255, 0, 0xc3};
static const u8 em24_anim19[] = {9, 32, 0, 0x42, 21, 16, 0, 0x63, 21, 8, 0, 0x43, 21, 255, 0, 0xc3};
static const u8 em24_anim20[] = {23, 15, 0, 0x40, 24, 15, 0, 0x41, 25, 15, 0, 0x40, 26, 15, 0, 0xc0, 0x10, 0};
static const u8 em24_anim21[] = {19, 15, 1, 0x40, 20, 15, 1, 0x40, 21, 15, 1, 0x41, 22, 15, 1, 0xc0, 0x10, 0};
static const u8 em24_anim0[] = {2, 255, 0, 0x80};
extern const u8 *const em25_anims[] = {
    em24_anim0, em24_anim1, em24_anim2, em24_anim3, em24_anim4, em24_anim5, em24_anim6, em24_anim7, em24_anim20,
    em24_anim21, em24_anim22, em24_anim23, em24_anim12, em24_anim13, em24_anim14, em24_anim15,
};

static const u8 em24_swordHitbox12[] = {0xf4, 0, 0, 0, 0, 0, 4, 2};
static const u8 em24_childHitbox[] = {0, 0, 7, 4, 4, 7, 6, 6}; // hitbox of the child object (GetTamaWork2(9))
// Index = e->action
static const EntityFunc em24_actionTable[] = {
    em24_init, em24_wait, em24_move, em24_fugofugo, em24_aimInit, em24_aimMove, em24_attackInit, em24_attack,
};
static const u8 em24_swordHitbox0[] = {0xfc, 0xf2, 0, 0, 0, 0, 2, 4};
extern const u8 *const em24_anims[] = {
    em24_anim0, em24_anim1, em24_anim2, em24_anim3, em24_anim4, em24_anim5, em24_anim6, em24_anim7, em24_anim8,
    em24_anim9, em24_anim10, em24_anim11, em24_anim12, em24_anim13, em24_anim14, em24_anim15, em24_anim16,
    em24_anim17, em24_anim18, em24_anim19,
};

static const u8 em24_swordHitbox1[] = {0xfe, 0xf1, 0, 0, 0, 0, 2, 4};
static const void *const em24_swordHitboxes[] = {
    em24_swordHitbox0, em24_swordHitbox1, em24_swordHitbox2, em24_swordHitbox3, em24_swordHitbox4, em24_swordHitbox5,
    em24_swordHitbox6, em24_swordHitbox7, em24_swordHitbox8, em24_swordHitbox9, em24_swordHitbox10,
    em24_swordHitbox11, em24_swordHitbox12, em24_swordHitbox13, em24_swordHitbox14, em24_swordHitbox15,
};
static const s8 em24_smokeOffsets[] = {0, 6, -6, 4, 0, -8, 6, 4};

// Per-frame update: runs the handler for the enemy's condition, then places the sword.
void Em24(Entity *e) {
    EnemyFunctionHandler(e, em24_actions);
    swordset(e);
}

// Normal condition: runs the handler of the current action.
void em24_normal(Entity *e) {
    em24_actionTable[e->action](e);
}

// Damage handler: makes the sword untouchable for a moment, lets an unaware enemy look around, then the shared
// knockback.
void em24_damage(Entity *e) {
    if (e->child != NULL) {
        if (e->child->iframes == 0) {
            e->child->iframes = 0xf4;
        }
    }
    if (e->action <= 2) {
        e->action = 3;
        charset(e, 0xc);
    }
    GenericKnockback(e, em24_actions);
}

// Creates the sword object and starts waiting.
void em24_init(Entity *e) {
    Entity *child = GetTamaWork2(9);
    if (child == NULL) {
        return;
    }
    ObjPosCopy(e, child);
    child->parent = e;
    e->child = child;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->statusFlags |= 0x80;
    e->hitbox = em24_childHitbox;
    e->animationState = Random() & 3;
    em24_waitSet(e);
}

// Waits for the timer, then starts to patrol.
void em24_wait(Entity *e) {
    if (--e->timer == 0) {
        moveSet(e);
    }
}

// Patrols for 240 frames, changing direction every 30 to 54 frames. A player within 0x34 makes it aim at them; at the
// end it stops to look around.
void em24_move(Entity *e) {
    V(e)->aimTarget = FindTargetInRange(e, 0x34, 0x34);
    if (V(e)->aimTarget != NULL) {
        aimSet(e);
        return;
    }
    if (--e->timer != 0) {
        if (--e->subtimer == 0) {
            e->subtimer = (Random() & 0x18) + 0x1e;
            e->direction = Random() & 0x18;
            charset(e, 4);
        }
        if (ProcessMovement0(e) == 0) {
            e->subtimer = 1;
        }
        UpdateAnimationSingleFrame(e);
    } else {
        e->action = 3;
        charset(e, 0xc);
    }
}

// Looks around (fugofugo, snuffling): a player seen within 0x58 is aimed at, else it patrols again when the animation
// ends.
void em24_fugofugo(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (V(e)->aimTarget == NULL) {
        V(e)->aimTarget = FindTargetInRange(e, 0x58, 0x58);
    }
    if ((e->frame & 0x20) && V(e)->aimTarget != NULL) {
        aimSet(e);
        return;
    }
    if (e->frame & 0x80) {
        moveSet(e);
    }
}

// Short pause after noticing a player, then follows them for 120 frames.
void em24_aimInit(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 5;
    e->timer = 0x78;
    e->subtimer = 0x1e;
    e->speed = 0x100;
}

// Follows the target; once it is in line and close in front (em24_crossCheck), starts the lunge. The sword does more
// damage during it.
void em24_aimMove(Entity *e) {
    if (e->subtimer != 0) {
        e->subtimer--;
    }
    if (e->subtimer == 0 && em24_crossCheck(e)) {
        e->action = 6;
        e->speed = 0x280;
        e->direction = (e->animationState & 3) << 3;
        charset(e, 0x10);
        e->child->attackDamage = 8;
        return;
    }
    e->child->attackDamage = 4;
    e->direction = GetDirectionToEntity(e, V(e)->aimTarget);
    charset(e, 8);
    ProcessMovement0(e);
    UpdateAnimationSingleFrame(e);
    if (--e->timer == 0) {
        em24_waitSet(e);
    }
}

// Steps back until animation frame flag 0x20 starts the lunge.
void em24_attackInit(Entity *e) {
    LinearMoveDirection(e, 0x40, e->direction ^ 0x10);
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x20) {
        e->action = 7;
    }
}

// Lunges forward with dust while the frame flag 0x20 is set, then waits.
void em24_attack(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x20) {
        ProcessMovement0(e);
        em24_kemuriSet(e);
        return;
    }
    if (e->frame & 0x80) {
        em24_waitSet(e);
    }
}

// Puts the sword at the carrier's position with the hitbox for the facing side and frame, hittable when the carrier is.
void swordset(Entity *e) {
    if (e->child == NULL) {
        return;
    }
    ObjPosCopy(e, e->child);
    e->child->hitbox = em24_swordHitboxes[((e->animationState & 3) << 2) + (e->frame & 3)];
    e->child->statusFlags = (e->child->statusFlags & 0x7f) | (e->statusFlags & 0x80);
}

// Switches to the animation baseAnim plus the facing side; on diagonals the current side is kept as long as it fits.
void charset(Entity *e, u8 baseAnim) {
    u8 facing = ((e->direction + 4) & 0x18) >> 3;
    if ((e->animationState & 0x1c) == baseAnim) {
        if ((e->direction & 7) != 4) {
            if (facing == (e->animationState & 3)) {
                return;
            }
            InitAnimationForceUpdate(e, e->animationState = baseAnim + facing);
            return;
        }
        if (((facing - (e->animationState & 3)) & 3) < 2) {
            return;
        }
        InitAnimationForceUpdate(e, e->animationState = baseAnim + facing);
        return;
    }
    InitAnimationForceUpdate(e, e->animationState = baseAnim + facing);
}

// Starts a 60 frame wait.
void em24_waitSet(Entity *e) {
    e->action = 1;
    e->timer = 0x3c;
    InitAnimationForceUpdate(e, e->animationState & 3);
}

// Starts the patrol.
void moveSet(Entity *e) {
    e->action = 2;
    e->timer = 0xf0;
    e->subtimer = 1;
    e->speed = 0x80;
    V(e)->aimTarget = NULL;
}

// Turns to the target and starts the pause before following.
void aimSet(Entity *e) {
    e->action = 4;
    e->timer = 0xf;
    e->direction = GetFacingDirection(e, V(e)->aimTarget);
    charset(e, 0);
}

// Returns TRUE when the target is in line and less than 0x38 ahead in the facing direction.
BOOL em24_crossCheck(Entity *e) {
    if (CheckTargetInLine(e, 0xc, V(e)->aimTarget) & 0x80) {
        switch (e->animationState & 3) {
            case 0:
                if (e->y.HALF.HI - V(e)->aimTarget->y.HALF.HI < 0x38) {
                    return TRUE;
                }
                break;
            case 1:
                if (V(e)->aimTarget->x.HALF.HI - e->x.HALF.HI < 0x38) {
                    return TRUE;
                }
                break;
            case 2:
                if (V(e)->aimTarget->y.HALF.HI - e->y.HALF.HI < 0x38) {
                    return TRUE;
                }
                break;
            case 3:
                if (e->x.HALF.HI - V(e)->aimTarget->x.HALF.HI < 0x38) {
                    return TRUE;
                }
                break;
        }
    }
    return FALSE;
}

// Spawns a puff of dust (kemuri) every 4th animation step, behind the feet by facing.
void em24_kemuriSet(Entity *e) {
    if ((e->frameDuration & 3) != 0) {
        return;
    }
    Entity *smoke = GetSetWork(0xf, 0x11, 0);
    if (smoke == NULL) {
        return;
    }
    const s8 *offset = em24_smokeOffsets + ((e->animationState & 3) * 2);
    ObjPosCopyOfs32(e, smoke, (s32)offset[0] << 16, (s32)offset[1] << 16);
}

// Per-frame update of em25: runs the handler for the enemy's condition.
void Em25(Entity *e) {
    EnemyFunctionHandler(e, em25_actions);
}

// Normal condition of em25: runs the handler of the current action.
void em25_normal(Entity *e) {
    em25_stateTable[e->action](e);
}

// Damage handler of em25: an unaware enemy looks around, then the shared knockback.
void em25_damage(Entity *e) {
    if (e->action <= 2) {
        e->action = 3;
        charset(e, 0xc);
    }
    GenericKnockback(e, em25_actions);
}

// Short pause after noticing a player, then starts to aim for 128 frames.
void em25_aimInit(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 5; e->timer = 0x80; e->subtimer = 0x10; e->speed = 0x100;
    e->animationState = (e->animationState & 3) + 8;
    InitAnimationForceUpdate(e, e->animationState);
}

// Keeps to the firing spot (getAimPos) and shoots when the target is in line. Stops when the target dies or leaves the
// side it faces.
void em25_aimMove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (V(e)->aimTarget->health == 0) {
        e->timer = 1;
    }
    u8 aimDir = ((GetDirectionToEntity(e, V(e)->aimTarget) + 4) & 0x18) >> 3;
    if ((e->animationState & 3) != aimDir) {
        e->timer = 1;
    }
    getAimPos(e);
    if ((u16)(e->x.HALF.HI - V(e)->aimX + 2) > 4 || (u16)(e->y.HALF.HI - V(e)->aimY + 2) > 4) {
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, V(e)->aimX, V(e)->aimY);
        ProcessMovement0(e);
    }
    if (e->subtimer != 0) {
        e->subtimer--;
    }
    if (e->subtimer == 0 && (e->frame & 1)) {
        if (crossCheck2(e)) {
            arrowSet(e);
        }
    }
    if (e->child != NULL) {
        arrowPosSet(e);
    }
    if (--e->timer == 0) {
        em24_waitSet(e);
    }
}

// Sets aimX/aimY to the spot 0x38 away from the target on the side the archer shoots from.
void getAimPos(Entity *e) {
    switch (e->animationState & 3) {
        case 0:
            V(e)->aimX = V(e)->aimTarget->x.HALF.HI;
            V(e)->aimY = V(e)->aimTarget->y.HALF.HI + 0x38;
            break;
        case 1:
            V(e)->aimX = V(e)->aimTarget->x.HALF.HI - 0x38;
            V(e)->aimY = V(e)->aimTarget->y.HALF.HI;
            break;
        case 2:
            V(e)->aimX = V(e)->aimTarget->x.HALF.HI;
            V(e)->aimY = V(e)->aimTarget->y.HALF.HI - 0x38;
            break;
        case 3:
            V(e)->aimX = V(e)->aimTarget->x.HALF.HI + 0x38;
            V(e)->aimY = V(e)->aimTarget->y.HALF.HI;
            break;
    }
}

// Returns TRUE when the target is in line in the direction the archer faces.
BOOL crossCheck2(Entity *e) {
    int hitInfo = CheckTargetInShotLine(e, 0xc, V(e)->aimTarget);
    if (hitInfo & 0x80) {
        if ((e->animationState & 3) == ((hitInfo & 0x18) >> 3)) {
            return TRUE;
        }
    }
    return FALSE;
}

// Creates an arrow flying in the facing direction.
void arrowSet(Entity *e) {
    Entity *child = GetTamaWork(8);
    if (child == NULL) {
        return;
    }
    child->direction = (e->animationState & 3) << 3;
    child->drawFlags.sortPriority = 3;
    child->parent = e;
    e->frame = 0;
    e->child = child;
}

// Holds the arrow at the bow, by facing.
void arrowPosSet(Entity *e) {
    const s8 *offset = em24_arrowOffsets + ((e->animationState & 3) * 2);
    ObjPosCopyOfs32(e, e->child, (s32)offset[0] << 16, (s32)offset[1] << 16);
}
