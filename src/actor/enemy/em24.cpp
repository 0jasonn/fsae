#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em24_4.h"
#include "actor/enemy/em24_2.h"
#include "actor/enemy/em24.h"
#include "actor/enemy/em24_3.h"

// Actor em24: fuwafuwa, Em24, em24_normal, em24_damage, em24_init, em24_wait, em24_move, em24_fugofugo, em24_aimInit,
// em24_aimMove, em24_attackInit, em24_attack, swordset, charset, em24_waitSet, moveSet, aimSet, em24_crossCheck,
// em24_kemuriSet, func_0204048c, em25_normal, em25_damage.

void fuwafuwa(Entity *e) {
    s32 phase = (frameCounter.frame + e->subtimer) & 0xf;
    if ((phase & 3) == 0) {
        e->z.HALF.HI = fuwafuwaTable[phase >> 2];
    }
}

void Em24(Entity *e) {
    EnemyFunctionHandler(e, em24_initStateTable);
    swordset(e);
}

void em24_normal(Entity *e) {
    em24_actionTable[e->action](e);
}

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
    GenericKnockback(e, em24_initStateTable);
}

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

void em24_wait(Entity *e) {
    if (--e->timer == 0) {
        moveSet(e);
    }
}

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

void em24_aimInit(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 5;
    e->timer = 0x78;
    e->subtimer = 0x1e;
    e->speed = 0x100;
}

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

void em24_attackInit(Entity *e) {
    LinearMoveDirection(e, 0x40, e->direction ^ 0x10);
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x20) {
        e->action = 7;
    }
}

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

void swordset(Entity *e) {
    if (e->child == NULL) {
        return;
    }
    ObjPosCopy(e, e->child);
    e->child->hitbox = em24_swordHitboxes[((e->animationState & 3) << 2) + (e->frame & 3)];
    e->child->statusFlags = (e->child->statusFlags & 0x7f) | (e->statusFlags & 0x80);
}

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

void em24_waitSet(Entity *e) {
    e->action = 1;
    e->timer = 0x3c;
    InitAnimationForceUpdate(e, e->animationState & 3);
}

void moveSet(Entity *e) {
    e->action = 2;
    e->timer = 0xf0;
    e->subtimer = 1;
    e->speed = 0x80;
    V(e)->aimTarget = NULL;
}

void aimSet(Entity *e) {
    e->action = 4;
    e->timer = 0xf;
    e->direction = GetFacingDirection(e, V(e)->aimTarget);
    charset(e, 0);
}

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

void func_0204048c(Entity *e) {
    EnemyFunctionHandler(e, em24_stateTable);
}

void em25_normal(Entity *e) {
    em25_stateTable[e->action](e);
}

void em25_damage(Entity *e) {
    if (e->action <= 2) {
        e->action = 3;
        charset(e, 0xc);
    }
    GenericKnockback(e, em24_stateTable);
}
