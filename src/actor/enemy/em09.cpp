#include "engine/functions.h"
#include "actor/enemy/em09.h"
#include "global.h"
#include "engine/player.h"

// Actor em09: tenka, searchCandle, purupuru, piyoriSet, Em09, em09_normal, em09_damage, em09_release, type2Move,
// em09_init, em09_wait, em09_appear, em09_move, em09_kuttsuki, em09_wait2, em09_type2_init, em09_type2_move,
// em09_seqSet, seqMove, kuttsukiReset, em09_kuttsuki_reset, Boss_RunStateTable, em10_normal.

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
            e->x.HALF.HI += em09_purupuruSway[(VBL(e)->launchTimer & 6) >> 1];
        }
    }
    return 1;
}

void piyoriSet(Entity *e) {
    e->action = 3;
    e->attackKnockback = 3;
    e->hitType = 0x47;
    e->collisionMask = 0x31ff;
    em08_seqSet(e, 4);
    e->groundFxOffsetY = 2;
}

void Em09(Entity *e) {
    Entity *partner;
    u8 actionIndex;
    if (e->type2 == 0) {
        func_02084700(e);
        partner = func_020849c8(e);
        if (partner != NULL) {
            if (e->action == 4) {
                kuttsukiReset(e);
            }
            func_02084ab8(e, partner);
        } else {
            actionIndex = GetNextFunction(e);
            em09_noPartnerActions[actionIndex](e);
        }
    } else {
        type2Move(e);
    }
}

void em09_normal(Entity *e) {
    em09_normalActions[e->action](e);
}

void em09_damage(Entity *e) {
    if (e->hitType == 0x14) {
        e->hitType = 0x13;
        e->hitbox = em09_hurtHitbox;
        e->statusFlags &= 0x7f;
        e->tileLo = VBT(e)->savedAttr;
        e->spriteSettings.basePalette = VBT(e)->savedPalette;
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        e->spriteSettings.tileHi = (VBT(e)->savedAttr & 0xff00) >> 8;
        e->spriteIndex = 0x2c;
        e->action++;
        InitAnimationForceUpdate(e, 2);
        e->parent->spriteSettings.draw = 1;
        InitAnimationForceUpdate(e->parent, 5);
        KemuriSet(e);
        if (e->contactedEntity->objKind == 8 || e->contactedEntity->objKind == 1) {
            e->child = playerWork[e->contactedEntity->type].entity;
        } else {
            e->child = EmGetAimPl();
        }
        return;
    }
    if (e->action == 4) {
        kuttsukiReset(e);
    }
    if (e->contactedEntity->objKind == 1) {
        if ((playerWork[e->contactedEntity->type].statusFlags & 2) == 0) {
            if (e->action == 2) {
                InitAnimationForceUpdate(e, 0);
                InitAnimationForceUpdate(e->parent, 3);
            }
            e->child = e->contactedEntity;
            e->child->statusFlags &= 0x7f;
            VBT(e)->savedChildFxOffsetY = e->child->groundFxOffsetY;
            e->collisionMask = em09_attrByChildType[e->child->type];
            e->action = 4;
            e->subtimer = 0;
            VBT(e)->latchTimer = 0x2d;
        } else {
            e->child = EmGetAimPl();
        }
    } else if (e->contactedEntity->objKind == 8) {
        e->child = playerWork[e->contactedEntity->type].entity;
    } else {
        e->child = EmGetAimPl();
    }
    e->direction = GetFacingDirection(e, e->child);
}

void em09_release(Entity *e) {
    func_02084788(e);
}

void type2Move(Entity *e) {
    Entity *parent = e->parent;
    e->x.HALF.HI = parent->x.HALF.HI;
    e->y.HALF.HI = parent->y.HALF.HI + 1;
    e->z.HALF.HI = parent->z.HALF.HI - 1;
    e->spriteSettings.oamPriority = parent->spriteSettings.oamPriority;
    e->spriteSettings.drawList = parent->spriteSettings.drawList;
    em09_type2Actions[e->action](e);
}

void em09_init(Entity *e) {
    Entity *child;
    Tbl3 altPalette;
    child = GetEnemyWork(9);
    if (child == NULL) {
        return;
    }
    e->parent = child;
    child->parent = e;
    child->type = e->type;
    child->type2 = 1;
    VBT(e)->savedPalette = e->spriteSettings.palette;
    e->spriteSettings.basePalette = em09_paletteByType[e->type];
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (gameState.themeNo == 2) {
        altPalette = *(Tbl3 *)em09_altPaletteA;
        e->spriteSettings.basePalette = altPalette.v[e->type];
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    }
    e->groundFxOffsetY = 2;
    e->statusFlags |= 0x80;
    e->hitbox = em09_hitbox;
    e->spriteSettings.draw = 1;
    VBT(e)->savedAttr = e->tileLo | (e->spriteSettings.tileHi << 8);
    e->tileLo = 0x28;
    e->spriteSettings.tileHi = 3;
    e->action++;
    e->timer = 0x78;
    InitAnimationForceUpdate(e, 0);
}

void em09_wait(Entity *e) {
    seqMove(e);
    if ((e->frame & 0x80) != 0) {
        InitAnimationForceUpdate(e, 0);
        InitAnimationForceUpdate(e->parent, 3);
        e->frameDuration = (Random() & 0xf0) + 1;
    }
}

void em09_appear(Entity *e) {
    seqMove(e);
    if ((e->frame & 0x80) != 0) {
        e->action++;
        e->timer = 8;
        e->animationState = 0;
        {
            int dir = GetDirectionToEntity(e, e->child);
            e->direction = dir;
            e->animationState = (dir & 0xff) >> 4;
        }
        InitAnimationForceUpdate(e, e->animationState);
        InitAnimationForceUpdate(e->parent, e->animationState + 3);
    } else if (e->frame == 1) {
        e->frame = 0;
        e->statusFlags |= 0x80;
    }
}

void em09_move(Entity *e) {
    if (--e->timer == 0) {
        e->timer = 8;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            e->child = playerWork[*Knife_Single_SinglePlay_GetInstance()].entity;
        }
        e->direction = GetDirectionToEntity(e, e->child);
        em09_seqSet(e);
    }
    ProcessMovement0(e);
    seqMove(e);
}

// em09_kuttsuki(OBJ_WORK_*): the boss holds its child (the partner player's kuttsuki); while the child is alive and
// its time limit (subtimer) has not run out, the child is positioned and the rupee drop counts down, otherwise the
// kuttsuki reset runs.
void em09_kuttsuki(Entity *e) {
    void *app;
    Entity *partner;
    Entity *target;
    u8 index;

    seqMove(e);
    seqMove(e);
    if (playerKeys[e->child->type] != 0) {
        e->subtimer++;
    }
    app = KnifeApp_getInstance();
    target = e->child;
    partner = data_0212c7d4[e->child->type];
    if (KnifeApp_isWirelessMode(app) == 0 && partner == NULL) {
        index = e->child->type ^ 1;
        if (data_0212c7d4[index] != NULL) {
            partner = data_0212c7d4[index];
            target = playerWork[index].entity;
        }
    }
    if (e->subtimer > 0x37 || partner == NULL || e->child->health == 0) {
        kuttsukiReset(e);
        return;
    }
    func_0208919c(e->child);
    playerWork[e->child->type].itemsBlocked |= 0x80;
    ObjPosCopyOfs32(e, e->child, 0, 1);
    e->child->z.HALF.HI = em09_kuttsukiZ[e->frame & 7];
    e->child->groundFxOffsetY = 0;
    VBT(e)->latchTimer--;
    if (VBT(e)->latchTimer != 0) {
        return;
    }
    VBT(e)->latchTimer = 0x2d;
    AddRupee(target, em09_rupeeByType[e->type]);
    SoundReq(0x95);
}

void em09_wait2(Entity *e) {
    u8 action;
    if (--e->subtimer == 0) {
        action = e->action;
        e->timer = 1;
        e->action = action - 2;
    }
    seqMove(e);
}

void em09_type2_init(Entity *e) {
    Tbl3 altPalette;
    e->spriteSettings.basePalette = em09_paletteByType[e->type];
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (gameState.themeNo == 2) {
        altPalette = *(Tbl3 *)em09_altPaletteB;
        e->spriteSettings.basePalette = altPalette.v[e->type];
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    }
    e->groundFxOffsetY = 0;
    e->tileLo = VBT(e->parent)->savedAttr;
    e->spriteSettings.tileHi = (VBT(e->parent)->savedAttr & 0xff00) >> 8;
    e->spriteIndex = 0x2c;
    e->action++;
}

void em09_type2_move(Entity *e) {
    if (VPW(e->parent)->childAlive == 0) {
        PutObjWork(e);
    }
}

void em09_seqSet(Entity *e) {
    u8 anim = EmCharDir2(e->direction);
    if (anim != 0xff && anim != e->animationState) {
        e->animationState = anim;
        InitAnimationForceUpdate(e, anim);
        InitAnimationForceUpdate(e->parent, anim + 3);
    }
}

void seqMove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    UpdateAnimationSingleFrame(e->parent);
}

void kuttsukiReset(Entity *e) {
    playerWork[e->child->type].jumpStatus = 0x41;
    playerWork[e->child->type].unk_0a = 0;
    playerWork[e->child->type].statusFlags &= 0xffef;
    e->child->zVelocity = 0x18000;
    e->child->statusFlags |= 0x80;
    e->child->iframes = 0xdc;
    e->child->z.HALF.HI = 0;
    e->child->groundFxOffsetY = VBT(e)->savedChildFxOffsetY;
    e->child->direction = e->child->animationState << 2;
    e->collisionMask = 0x21ff;
    e->action++;
    e->subtimer = 0x3c;
    if (e->iframes == 0) {
        e->iframes = 0xf4;
    }
}

void em09_kuttsuki_reset(Entity *e) {
    if (e->action == 4) {
        kuttsukiReset(e);
    }
}

void Boss_RunStateTable(Entity *e) {
    EnemyFunctionHandler(e, em10_actions);
}

void em10_normal(Entity *e) {
    em10_normalActions[e->action](e);
}
