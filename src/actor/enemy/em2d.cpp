#include "engine/functions.h"
#include "actor/enemy/em2d.h"
#include "global.h"
#include "engine/player.h"

// Actor em2d: Em2d, em2c_type0_init_034878, type0_1stDemo, em2c_type0_1stDemoWait_034b44, type0_1stWait,
// type0_1stOpen, type0_1stCercle, type0_1stClose, type0_2ndDemo, type0_2ndGetdir, em2c_type0_2ndMove_034ea0,
// type0_2ndAttack, type0_2ndOpen, type0_2ndBlossom, type0_2ndClose, type0_3rdDemo, type0_3rdCercle, type0_3rdOpen,
// type0_3rdBlossom, type0_3rdClose, type0_3rdAimInit, type0_3rdAimMove, type0_3rdAttack, type0_DieDemo0,
// type0_DieDemo1, type0_DieDemo2, em2c_type1_init_0356bc, em2c_type1_wait_0356f4, type1_attackWait, type1_attack,
// damageSet, damagecheck, openInit, differentColSet, openEndSet, closeInit, closeEndSet, kukiSet, flowerDie, seedSet,
// cercleMoveC, cercleMove2, cercleMoveC2, testiRupeeSet.

void Em2d(Entity *e) {
    if (e->type == 0) {
        em2d_type0Actions[e->action](e);
        V(e)->cycleTimer--;
    } else {
        em2d_type1Actions[e->action](e);
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        return;
    }
    if (em2d_retargetState.lastPlayer != *Knife_Single_SinglePlay_GetInstance()) {
        em2d_retargetState.lastPlayer = *Knife_Single_SinglePlay_GetInstance();
        em2d_retargetState.retargetTimer = 0xb4;
    }
    if (em2d_retargetState.retargetTimer != 0) {
        em2d_retargetState.retargetTimer--;
    }
}

void em2c_type0_init_034878(Entity *e) {
    if (kukiSet(e) == 0) {
        return;
    }
    switch (e->type2) {
        case 0:
            e->action = 1;
            e->timer = 0x78;
            e->subtimer = 0x96;
            e->speed = 0x100;
            e->health = em2d_healthType0[gameState.level - 1];
            V(e)->orbitRadius = 0x10;
            InitAnimationForceUpdate(e, 3);
            break;
        case 1: {
            e->action = 7;
            e->timer = 0x3c;
            e->health = em2d_healthType1[gameState.level - 1];
            V(e)->orbitRadius = 0x10;
            InitAnimationForceUpdate(e, 3);
            Entity *fx = GetSetWork(0xf, 2, 0x20);
            if (fx != NULL) {
                ObjPosCopy(e, fx);
            }
            break;
        }
        case 2: {
            e->action = 0xe;
            e->timer = 0x96;
            e->speed = 0x100;
            e->health = em2d_healthType2[gameState.level - 1];
            V(e)->orbitRadius = 0x10;
            e->direction = Random() & 0x1f;
            InitAnimationForceUpdate(e, (e->animationState = ((e->direction + 2) >> 2) & 7) + 0x14);
            Entity *fx = GetSetWork(0xf, 2, 0x20);
            if (fx != NULL) {
                ObjPosCopy(e, fx);
            }
            EnqueueSFX(0x9e);
            break;
        }
    }
    e->spriteSettings.basePalette = e->parent->spriteSettings.palette;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    e->spriteSettings.draw = 1;
    e->hitbox = em2d_closeHitbox;
    V(e)->cycleTimer = Random();
    em2d_retargetState.retargetTimer = 0;
    em2d_retargetState.lastPlayer = 0;
}

void type0_1stDemo(Entity *e) {
    if (gameState.periodicFlag & 0x80) {
        return;
    }
    if (e->timer != 0) {
        if (--e->timer != 0) {
            return;
        }
        InitAnimationForceUpdate(e, (e->animationState = ((e->direction + 0x10) >> 5) & 7) + 0x14);
        EnqueueSFX(0x9e);
    }
    ObjPosCopyOfs32(e->parent, e, (s16)((V(e)->orbitRadius * trigTable[e->direction]) >> 8) << 16,
                  (s16)(-4 - ((V(e)->orbitRadius * trigTable[e->direction + 0x40]) >> 8)) << 16);
    V(e)->orbitRadius++;
    if (V(e)->orbitRadius >= 0x40) {
        e->action = 2;
        e->timer = 0x3c;
    }
}

void em2c_type0_1stDemoWait_034b44(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 3;
    e->timer = 0x5a;
    e->speed = em2d_demoSpeeds[gameState.level - 1];
    VE(e->parent)->eventFlags |= (u8)flagBits[V(e)->eventBitIndex];
}

void type0_1stWait(Entity *e) {
    cercleMoveC2(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 4;
    openInit(e);
    V(e)->petal->spriteSettings.basePalette = e->spriteSettings.basePalette;
    V(e)->petal->spriteSettings.palette = V(e)->petal->spriteSettings.basePalette;
}

void type0_1stOpen(Entity *e) {
    cercleMove2(e);
    if (V(e)->petal != NULL) {
        UpdateAnimationSingleFrame(V(e)->petal);
    }
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 5;
    e->timer = 0x5a;
    openEndSet(e);
}

void type0_1stCercle(Entity *e) {
    if (damagecheck(e) != 0 && e->health == 0) {
        flowerDie(e);
        return;
    }
    if (e->timer == 0) {
        if (e->iframes == 0) {
            e->action = 6;
            closeInit(e);
        }
    } else {
        e->timer--;
    }
    cercleMove2(e);
    if (V(e)->petal != NULL) {
        UpdateAnimationSingleFrame(V(e)->petal);
    }
}

void type0_1stClose(Entity *e) {
    cercleMove2(e);
    if (V(e)->petal != NULL) {
        UpdateAnimationSingleFrame(V(e)->petal);
    }
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 3;
    e->timer = 0x3c;
    closeEndSet(e);
    InitAnimationForceUpdate(e, (e->animationState = ((e->direction + 2) >> 2) & 7) + 0x14);
}

void type0_2ndDemo(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    e->action = 8;
    VE(e->parent)->eventFlags |= (u8)flagBits[V(e)->eventBitIndex];
    EnqueueSFX(0x9e);
}

void type0_2ndGetdir(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    e->action = 9;
    e->timer = (Random() & 0x3f) + 0xb4;
    if (gameState.playerCount != 2) {
        e->speed = 0x120;
    } else {
        e->speed = 0x100;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (em2d_retargetState.retargetTimer == 0) {
            V(e)->aimTarget = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        }
        if (V(e)->aimTarget == NULL) {
            V(e)->aimTarget = EmGetAimPl();
        }
    } else {
        V(e)->aimTarget = EmGetAimPl();
    }
    if (V(e)->aimTarget == NULL) {
        return;
    }
    e->direction = GetDirectionToEntity(e, V(e)->aimTarget);
    InitAnimationForceUpdate(e, (e->animationState = ((e->direction + 2) >> 2) & 7) + 0x14);
}

void em2c_type0_2ndMove_034ea0(Entity *e) {
    if (V(e)->phaseFlags & 0x80) {
        e->action = 0xb;
        openInit(e);
        return;
    }
    if (e->contactFlags & 0x80) {
        u8 index = e->contactedEntity->type;
        if (index < 4) {
            V(e)->aimTarget = playerWork[index].entity;
        }
    }
    if (--e->timer != 0) {
        if ((e->timer & 3) == 0) {
            TurnDirectionToward(e, GetDirectionToEntity(e, V(e)->aimTarget));
            int anim = ((e->direction + 2) >> 2) & 7;
            if (anim != e->animationState) {
                InitAnimationForceUpdate(e, (e->animationState = anim) + 0x14);
            }
        }
        MoveDir(e);
    } else {
        e->action = 0xa;
    }
}

void type0_2ndAttack(Entity *e) {
    if (V(e)->phaseFlags & 0x80) {
        e->action = 0xb;
        openInit(e);
        ObjPosCopy(e->child, e);
        return;
    }
    UpdateAnimationSingleFrame(e);
    if (e->frame & 1) {
        e->frame = 0;
        seedSet(e);
        return;
    }
    if (e->frame & 0x80) {
        e->action = 8;
    }
}

void type0_2ndOpen(Entity *e) {
    if (V(e)->petal != NULL) {
        UpdateAnimationSingleFrame(V(e)->petal);
    }
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 0xc;
    e->timer = 0xf0;
    openEndSet(e);
}

void type0_2ndBlossom(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        if (damagecheck(e) == 0) {
            return;
        }
        if (e->health != 0) {
            return;
        }
        flowerDie(e);
        return;
    }
    if (e->iframes != 0) {
        return;
    }
    e->action = 0xd;
    closeInit(e);
}

void type0_2ndClose(Entity *e) {
    if (V(e)->petal != NULL) {
        UpdateAnimationSingleFrame(V(e)->petal);
    }
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 8;
    e->timer = 0x1e;
    V(e)->orbitRadius = 0x10;
    closeEndSet(e);
}

void type0_3rdDemo(Entity *e) {
    MoveDir(e);
    if (--e->timer != 0) {
        return;
    }
    e->action = 0xf;
    e->speed = em2d_thirdDemoSpeeds[gameState.level - 1];
    V(e)->phaseFlags = 1;
    VE(e->parent)->eventFlags |= (u8)flagBits[V(e)->eventBitIndex];
}

void type0_3rdCercle(Entity *e) {
    if ((V(e)->phaseFlags & 0xc0) == 0xc0) {
        e->action = 0x10;
        openInit(e);
        differentColSet(e);
        ObjPosCopy(e->child, e);
        return;
    }
    V(e)->phaseFlags &= 0x3f;
    cercleMoveC(e);
}

void type0_3rdOpen(Entity *e) {
    if (V(e)->petal != NULL) {
        UpdateAnimationSingleFrame(V(e)->petal);
    }
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 0x11;
    e->timer = 0xf0;
    openEndSet(e);
}

void type0_3rdBlossom(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        if (damagecheck(e) == 0) {
            return;
        }
        if (e->health != 0) {
            return;
        }
        e->health = 0xff;
        e->action = 0x16;
        e->timer = 0xb4;
        e->statusFlags &= 0x7f;
        e->drawFlags.sortPriority = 3;
        if (V(e)->petal != NULL) {
            V(e)->petal->statusFlags &= 0x7f;
            V(e)->petal->drawFlags.sortPriority = 3;
        }
        e->direction = Random() & 0xf;
        e->speed = 0x400;
        V(e)->orbitRadius = 0xf;
        V(e->parent)->phaseFlags = 0xffff;
        return;
    }
    if (e->iframes != 0) {
        return;
    }
    e->action = 0x12;
    V(e)->phaseFlags ^= 2;
    closeInit(e);
}

void type0_3rdClose(Entity *e) {
    if (V(e)->petal != NULL) {
        UpdateAnimationSingleFrame(V(e)->petal);
    }
    UpdateAnimationSingleFrame(e);
    if (!(e->frame & 0x80)) {
        return;
    }
    V(e)->orbitRadius = 0x10;
    closeEndSet(e);
    if (V(e)->phaseFlags & 2) {
        e->action = 0x13;
        e->timer = 0x1e;
        return;
    }
    e->action = 0xe;
    e->timer = 0x96;
    e->speed = 0x100;
    e->direction = GetFacingDirection(e->parent, e);
    InitAnimationForceUpdate(e, (e->animationState = ((e->direction + 2) >> 2) & 7) + 0x14);
}

void type0_3rdAimInit(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    e->action = 0x14;
    e->timer = 0x78;
    e->speed = 0x120;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        if (em2d_retargetState.retargetTimer == 0) {
            V(e)->aimTarget = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        }
        if (V(e)->aimTarget == NULL) {
            V(e)->aimTarget = EmGetAimPl();
        }
    } else {
        V(e)->aimTarget = EmGetAimPl();
    }
    e->direction = GetDirectionToEntity(e, V(e)->aimTarget);
    InitAnimationForceUpdate(e, (e->animationState = ((e->direction + 2) >> 2) & 7) + 0x14);
}

void type0_3rdAimMove(Entity *e) {
    if ((V(e)->phaseFlags & 0xc0) == 0xc0) {
        e->action = 0x10;
        openInit(e);
        differentColSet(e);
        ObjPosCopy(e->child, e);
        return;
    }
    V(e)->phaseFlags &= 0x3f;
    if ((e->contactFlags & 0x80) && e->contactedEntity->type < 4) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            if (em2d_retargetState.retargetTimer == 0) {
                V(e)->aimTarget = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
            }
            if (V(e)->aimTarget == NULL) {
                V(e)->aimTarget = playerWork[e->contactedEntity->type].entity;
            }
        } else {
            V(e)->aimTarget = playerWork[e->contactedEntity->type].entity;
        }
    }
    if (--e->timer != 0) {
        if ((e->timer & 3) == 0) {
            TurnDirectionToward(e, GetDirectionToEntity(e, V(e)->aimTarget));
            int anim = ((e->direction + 2) >> 2) & 7;
            if (anim != e->animationState) {
                InitAnimationForceUpdate(e, (e->animationState = anim) + 0x14);
            }
        }
        MoveDir(e);
    } else {
        e->action = 0x15;
    }
}

void type0_3rdAttack(Entity *e) {
    if ((V(e)->phaseFlags & 0xc0) == 0xc0) {
        e->action = 0x10;
        openInit(e);
        differentColSet(e);
        ObjPosCopy(e->child, e);
        return;
    }
    V(e)->phaseFlags &= 0x3f;
    UpdateAnimationSingleFrame(e);
    if (e->frame & 1) {
        e->frame = 0;
        seedSet(e);
        return;
    }
    if (e->frame & 0x80) {
        e->action = 0x13;
    }
}

void type0_DieDemo0(Entity *e) {
    if (e->iframes != 0) {
        return;
    }
    if (--e->timer == 0) {
        e->action = 0x17;
        return;
    }
    if ((e->timer & 0xf) == 0) {
        e->direction = Random() & 0x1f;
        SoundReq(0x2e);
    }
    MoveDir(e);
}

void type0_DieDemo1(Entity *e) {
    e->x.HALF.HI += em2d_dieSway[e->timer & 3];
    if (++e->timer >= 0x3c) {
        e->timer = 0x1e;
        e->action = 0x18;
    }
}

void type0_DieDemo2(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    flowerDie(e);
}

void em2c_type1_init_0356bc(Entity *e) {
    e->action = 1;
    e->health = 0xff;
    e->statusFlags &= 0x7f;
    e->hitType = 0x3f;
    e->hitbox = em2d_type1Hitbox;
}

void em2c_type1_wait_0356f4(Entity *e) {
    Entity *parent = e->parent;
    if (parent->type2 != 0 || VCT(parent->parent)->flowerCount != 1) {
        return;
    }
    if (!(e->statusFlags & 0x80)) {
        return;
    }
    e->action = 2;
    e->timer = (Random() + 0x1e) & 0xf;
}

void type1_attackWait(Entity *e) {
    if (--e->timer == 0) {
        e->action = 3;
        InitAnimationForceUpdate(e, 9);
    }
    if (!(e->statusFlags & 0x80)) {
        e->action = 1;
    }
}

void type1_attack(Entity *e) {
    e->z.HALF.HI = em2d_attackZ[(e->frame >> 4) & 3];
    e->parent->z.HALF.HI = e->z.HALF.HI;
    if (e->frame & 1) {
        Entity *proj = GetTamaWork(0xd);
        if (proj != NULL) {
            proj->direction = GetFacingDirection(e, playerWork[Random() % gameState.playerCount].entity);
            ObjPosCopy(e, proj);
            e->frame = 0;
            EnqueueSFX(0xa5);
        }
    } else if (e->frame == 0x80) {
        e->action = 2;
        e->timer = (Random() + 0x1e) & 0xf;
        InitAnimationForceUpdate(e, 8);
    }
    if (!(e->statusFlags & 0x80)) {
        e->action = 1;
    }
}

void damageSet(Entity *e, Entity *src) {
    V(e)->phaseFlags |= 1;
    u8 damage = src->contactedEntity->attackDamage;
    if (e->health < damage) {
        e->health = 0;
    } else {
        e->health -= damage;
    }
    e->iframes = src->contactedEntity->attackKnockback < 0 ? -0x10 - src->contactedEntity->attackKnockback : src->contactedEntity->attackKnockback + 0x10;
    if (V(e)->petal != NULL) {
        V(e)->petal->iframes = e->iframes;
    }
    EnqueueSFX(0x2d);
}

BOOL damagecheck(Entity *e) {
    Entity *other = V(e)->petal;
    if (other != NULL && other->spriteSettings.basePalette == e->spriteSettings.basePalette) {
        if (e->contactFlags & 0x80) {
            if ((u16)(e->contactFlags - 0x84) <= 0x9f) {
                if (e->spriteSettings.basePalette - 7 == e->contactedEntity->type) {
                    damageSet(e, e);
                    return TRUE;
                }
            } else {
                e->iframes = 0xf8;
                other->iframes = 0xf8;
            }
        } else if (other->contactFlags & 0x80) {
            if ((u16)(other->contactFlags - 0x84) <= 0x9f) {
                if (other->spriteSettings.basePalette - 7 == other->contactedEntity->type) {
                    damageSet(e, other);
                    return TRUE;
                }
            } else {
                e->iframes = 0xf8;
                other->iframes = 0xf8;
            }
        }
    } else {
        u32 flags = 0;
        if ((e->contactFlags & 0x80) && (u16)(e->contactFlags - 0x84) <= 0x9f) {
            flags = 0x10;
            if (e->spriteSettings.basePalette - 7 == e->contactedEntity->type) {
                flags |= 1;
            }
        }
        if (other != NULL && (other->contactFlags & 0x80) && (u16)(other->contactFlags - 0x84) <= 0x9f) {
            flags |= 0x20;
            if (other->spriteSettings.basePalette - 7 == other->contactedEntity->type) {
                flags |= 2;
            }
        }
        if (flags != 0) {
            if ((flags & 3) == 3) {
                Entity *src = e;
                if (other != NULL && e->contactedEntity->attackDamage < other->contactedEntity->attackDamage) {
                    src = other;
                }
                damageSet(e, src);
                return TRUE;
            }
            if ((flags & 3) == 0) {
                e->iframes = 0xf8;
                if (V(e)->petal != NULL) {
                    V(e)->petal->iframes = 0xf8;
                }
            }
        }
    }
    return FALSE;
}

// openInit (0x02035a8c): picks a random sprite colour group (7 + Random() % players) for the flower, passes a new random
// one (wireless mode with phaseFlags set) or its own group to the petal, and starts the open animations.
// The petal's palette = basePalette copy is written in both branches: the compiler merges the two copies into one tail, which keeps
// the following `mov r1, #5` out of that block (with one copy after the if/else it is hoisted and the petal pointer
// moves to r3).
void openInit(Entity *e) {
    void *app;

    e->spriteSettings.basePalette = (Random() % gameState.playerCount) + 7;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (V(e)->petal != NULL) {
        app = KnifeApp_getInstance();
        if (V(e)->phaseFlags != 0 && KnifeApp_isWirelessMode(app) != 0) {
            V(e)->petal->spriteSettings.basePalette = (Random() % gameState.playerCount) + 7;
            V(e)->petal->spriteSettings.palette = V(e)->petal->spriteSettings.basePalette;
        } else {
            V(e)->petal->spriteSettings.basePalette = e->spriteSettings.palette;
            V(e)->petal->spriteSettings.palette = V(e)->petal->spriteSettings.basePalette;
        }
        V(e)->petal->spriteSettings.draw = 1;
        InitAnimationForceUpdate(V(e)->petal, 5);
    }
    InitAnimationForceUpdate(e, 4);
    EnqueueSFX(0xa2);
}

void differentColSet(Entity *e) {
    if (V(e)->petal == NULL) {
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        return;
    }
    V(e)->petal->spriteSettings.basePalette = em2d_petalColors[e->spriteSettings.palette][Random() % (gameState.playerCount - 1)];
    V(e)->petal->spriteSettings.palette = V(e)->petal->spriteSettings.basePalette;
}

void openEndSet(Entity *e) {
    Entity *other = V(e)->petal;
    if (other == NULL) {
        return;
    }
    e->hitType = 0x3f;
    e->hitbox = em2d_openHitbox;
    other->statusFlags |= 0x80;
    InitAnimationForceUpdate(V(e)->petal, 8);
    V(e)->petal->frameDuration += Random() & 7;
}

void closeInit(Entity *e) {
    Entity *other = V(e)->petal;
    e->hitType = 0x40;
    e->hitbox = em2d_closeHitbox;
    if (other != NULL) {
        other->statusFlags &= 0x7f;
        InitAnimationForceUpdate(V(e)->petal, 7);
    }
    InitAnimationForceUpdate(e, 6);
}

void closeEndSet(Entity *e) {
    V(e)->phaseFlags &= 0x3f;
    e->spriteSettings.basePalette = e->parent->spriteSettings.palette;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (V(e)->petal != NULL) {
        V(e)->petal->spriteSettings.draw = 0;
    }
    InitAnimationForceUpdate(e, 3);
}

BOOL kukiSet(Entity *e) {
    Entity *partA;
    Entity *partB;
    Entity *partC;
    Entity *partD;
    if ((partA = GetObjWork()) != NULL && (partB = GetObjWork2(partA)) != NULL && (partC = GetObjWork2(partB)) != NULL &&
        (partD = GetObjWork2(partC)) != NULL) {
        partA->objKind = 3;
        partB->objKind = 3;
        partC->objKind = 3;
        partD->objKind = 3;
        partA->objId = 0x2d;
        partB->objId = 0x2c;
        partC->objId = 0x2c;
        partD->objId = 0x2c;
        partA->type = 1;
        partB->type = 2;
        partC->type = 2;
        partD->type = 2;
        partB->type2 = (e->type2 << 4) | 3;
        partC->type2 = (e->type2 << 4) | 2;
        partD->type2 = (e->type2 << 4) | 1;
        partA->parent = e;
        partB->parent = e;
        partC->parent = e;
        partD->parent = e;
        partB->child = e;
        partC->child = partB;
        partD->child = partC;
        ObjPosCopy(e, partA);
        ObjPosCopy(e, partB);
        ObjPosCopy(e, partC);
        ObjPosCopy(e, partD);
        RegistObjWork(4, partA);
        RegistObjWork(4, partB);
        RegistObjWork(4, partC);
        RegistObjWork(4, partD);
        V(e)->petal = partA;
        if (e->type2 == 2) {
            partB->timer = 0x1e;
            partC->timer = 0x3c;
            partD->timer = 0x5a;
        } else {
            partB->timer = 0xf;
            partC->timer = 0x1e;
            partD->timer = 0x2d;
        }
        if (VS(e->child)->segmentA == NULL) {
            VS(e->child)->segmentA = partD;
            V(e)->segmentSlot = &VS(e->child)->segmentA;
            return TRUE;
        }
        if (VS(e->child)->segmentB == NULL) {
            VS(e->child)->segmentB = partD;
            V(e)->segmentSlot = &VS(e->child)->segmentB;
            return TRUE;
        } else {
            VS(e->child)->segmentC = partD;
            V(e)->segmentSlot = &VS(e->child)->segmentC;
            return TRUE;
        }
    }
    return FALSE;
}

void flowerDie(Entity *e) {
    *V(e)->segmentSlot = NULL;
    VCT(e->parent)->flowerCount--;
    Entity *fx = GetSetWork(0xf, 1, 0);
    if (fx != NULL) {
        ObjPosCopy(e, fx);
    }
    testiRupeeSet(e);
    e->action = 0x19;
    e->spriteSettings.draw = 0;
    e->statusFlags &= 0x7f;
    e->health = 0;
    if (V(e)->petal != NULL) {
        PutObjWork(V(e)->petal);
    }
}

void seedSet(Entity *e) {
    Entity *proj = GetTamaWork(0xe);
    if (proj == NULL) {
        return;
    }
    proj->direction = e->animationState << 2;
    ObjPosCopyOfs32(e, proj, em2d_seedOffsets[e->animationState * 2] << 16, em2d_seedOffsets[e->animationState * 2 + 1] << 16);
    EnqueueSFX(0xa5);
}

// cercleMoveC (0x02035ff8): turns to face the parent, sets the animation from the facing direction,
// then steps twice (direction is advanced by 8 in between).
void cercleMoveC(Entity *e) {
    int facing = GetFacingDirection(e->parent, e);
    u8 anim = ((facing & 0xff) + 2) >> 2 & 7;
    e->direction = facing;
    if (e->animationState != anim) {
        e->animationState = anim;
        InitAnimationForceUpdate(e, anim + 0x14);
    }
    MoveDir(e);
    e->direction = (e->direction + 8) & 0x1f;
    MoveDir(e);
}

void cercleMove2(Entity *e) {
    e->direction++;
    e->x.HALF.HI = e->parent->x.HALF.HI + ((V(e)->orbitRadius * trigTable[e->direction]) >> 8);
    e->y.HALF.HI = e->parent->y.HALF.HI - ((V(e)->orbitRadius * trigTable[e->direction + 0x40]) >> 8);
}

void cercleMoveC2(Entity *e) {
    e->direction++;
    int anim = ((e->direction + 0x10) >> 5) & 7;
    if (e->animationState != anim) {
        e->animationState = anim;
        InitAnimationForceUpdate(e, anim + 0x14);
    }
    e->x.HALF.HI = e->parent->x.HALF.HI + ((V(e)->orbitRadius * trigTable[e->direction]) >> 8);
    e->y.HALF.HI = e->parent->y.HALF.HI - ((V(e)->orbitRadius * trigTable[e->direction + 0x40]) >> 8);
}

void testiRupeeSet(Entity *e) {
    if (e->type >= 2) {
        return;
    }
    const u8 *itemIds;
    u8 i;
    u8 itemIndex;
    u8 dropDir;
    dropDir = (GetFacingDirection(e->parent, e) - 3) & 0x1f;
    itemIndex = Random() & 3;
    itemIds = &em2d_rupeeItems[Random() & 0xc];
    for (i = 0; i < 4; i++) {
        Entity *item = GetSetWork(0, itemIds[itemIndex], 1);
        if (item != NULL) {
            item->direction = dropDir | 0x80;
            ObjPosCopy(e, item);
        }
        dropDir = (dropDir + 2) & 0x1f;
        itemIndex = (itemIndex + 1) & 3;
    }
}
