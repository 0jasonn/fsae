#include "engine/functions.h"
#include "actor/enemy/em09.h"
#include "global.h"
#include "engine/player.h"

// Helpers of em08 (fuse, candle search, dazed state), actor em09 and the entry points of em10.
//
// em09 is made of two objects, the body (type2 0) and a second picture that follows it (type2 1). It first shows other
// graphics, reveals itself when hit, walks after a player, clings to them and takes their rupees.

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
            e->x.HALF.HI += em09_purupuruSway[(VBL(e)->launchTimer & 6) >> 1];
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

// Per-frame update. The body runs the handler for its condition (or func_02084ab8 when func_020849c8 returns an object,
// letting go of a clung player first); the second object just follows the body.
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

// Normal condition: runs the handler of the current action.
void em09_normal(Entity *e) {
    em09_normalActions[e->action](e);
}

// Damage handler. The first hit reveals the enemy. Later, touching a player makes it cling to that player (action 4);
// any other contact turns it towards the player behind it.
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

// Knockback: only the shared knockback code (func_02084788).
void em09_release(Entity *e) {
    func_02084788(e);
}

// Update of the second object: stays at the body's position, just in front of it, and runs its action.
void type2Move(Entity *e) {
    Entity *parent = e->parent;
    e->x.HALF.HI = parent->x.HALF.HI;
    e->y.HALF.HI = parent->y.HALF.HI + 1;
    e->z.HALF.HI = parent->z.HALF.HI - 1;
    e->spriteSettings.oamPriority = parent->spriteSettings.oamPriority;
    e->spriteSettings.drawList = parent->spriteSettings.drawList;
    em09_type2Actions[e->action](e);
}

// Creates the second object, then takes on the disguise (other tiles and palette by type) and keeps the real graphics
// for later.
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

// Disguised: animates, and after each pass holds the picture for a random time.
void em09_wait(Entity *e) {
    seqMove(e);
    if ((e->frame & 0x80) != 0) {
        InitAnimationForceUpdate(e, 0);
        InitAnimationForceUpdate(e->parent, 3);
        e->frameDuration = (Random() & 0xf0) + 1;
    }
}

// Plays the reveal animation, switches hits on at frame 1 and then starts to walk towards the player.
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

// Walks, aiming at the player again every 8 frames (in single player mode the controlled player).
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

// Clings to the player (child) and takes rupees every 45 frames, the amount given by type. Lets go when the player has
// pressed keys in more than 0x37 frames, has no rupees left or has no health.
void em09_kuttsuki(Entity *e) {
    void *app;
    s32 rupees;
    Entity *target;
    u8 index;

    seqMove(e);
    seqMove(e);
    if (playerKeys[e->child->type] != 0) {
        e->subtimer++;
    }
    app = KnifeApp_getInstance();
    target = e->child;
    rupees = gameState_rupees[e->child->type];
    if (KnifeApp_isWirelessMode(app) == 0 && rupees == 0) {
        index = e->child->type ^ 1;
        if (gameState_rupees[index] != 0) {
            rupees = gameState_rupees[index];
            target = playerWork[index].entity;
        }
    }
    if (e->subtimer > 0x37 || rupees == 0 || e->child->health == 0) {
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

// After letting go: waits subtimer frames, then walks again.
void em09_wait2(Entity *e) {
    u8 action;
    if (--e->subtimer == 0) {
        action = e->action;
        e->timer = 1;
        e->action = action - 2;
    }
    seqMove(e);
}

// Second object: takes the real graphics saved by the body and the palette for the type.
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

// Removes the second object once the body was freed (its next pointer is NULL).
void em09_type2_move(Entity *e) {
    if (VPW(e->parent)->childAlive == 0) {
        PutObjWork(e);
    }
}

// Switches both objects to the animation of the facing side when it changes.
void em09_seqSet(Entity *e) {
    u8 anim = EmCharDir2(e->direction);
    if (anim != 0xff && anim != e->animationState) {
        e->animationState = anim;
        InitAnimationForceUpdate(e, anim);
        InitAnimationForceUpdate(e->parent, anim + 3);
    }
}

// Steps the animation of both objects.
void seqMove(Entity *e) {
    UpdateAnimationSingleFrame(e);
    UpdateAnimationSingleFrame(e->parent);
}

// Lets go of the player: makes them hop and be invincible for a while, and starts the 60 frame pause.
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

// Lets go of the player if it is clinging (action 4).
void em09_kuttsuki_reset(Entity *e) {
    if (e->action == 4) {
        kuttsukiReset(e);
    }
}

// Per-frame update of em10: runs the handler for the enemy's condition (em10_actions).
void Boss_RunStateTable(Entity *e) {
    EnemyFunctionHandler(e, em10_actions);
}

// Normal condition of em10: runs the handler of the current action.
void em10_normal(Entity *e) {
    em10_normalActions[e->action](e);
}
