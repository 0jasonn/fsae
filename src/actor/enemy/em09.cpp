#include "engine/functions.h"
#include "actor/enemy/em09.h"
#include "global.h"
#include "engine/player.h"

// Actor em09.
//
// It is made of two objects, the body (type2 0) and a second picture that follows it (type2 1). It first shows other
// graphics, reveals itself when hit, walks after a player, clings to them and takes their rupees.

void em09_release(Entity *e);

static const u16 em09_attrByChildType[] = {0x21fe, 0x21fb, 0x21ef, 0x21bf};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em09_anim0[] = {
    0, 10, 0, 0x40, 1, 10, 0, 0x41, 2, 10, 0, 0x42, 3, 10, 0, 0x43, 4, 10, 0, 0xc4, 0x14, 0,
};
static const u8 em09_anim1[] = {
    0, 10, 1, 0x40, 1, 10, 1, 0x41, 2, 10, 1, 0x42, 3, 10, 1, 0x43, 4, 10, 1, 0xc4, 0x14, 0,
};
static const u8 em09_anim2[] = {
    5, 8, 0, 0, 6, 8, 0, 0, 7, 5, 0, 0, 8, 4, 0, 0, 9, 4, 0, 1, 10, 4, 0, 0,
    11, 4, 0, 0, 0, 4, 0, 0, 11, 4, 0, 0, 0, 255, 0, 0x80,
};
static const u8 em09_anim3[] = {12, 10, 0, 0, 13, 10, 0, 0, 14, 10, 0, 0, 15, 10, 0, 0, 16, 10, 0, 0x80, 0x14, 0};
static const u8 em09_anim4[] = {12, 10, 1, 0, 13, 10, 1, 0, 14, 10, 1, 0, 15, 10, 1, 0, 16, 10, 1, 0x80, 0x14, 0};
static const u8 em09_anim5[] = {
    17, 8, 0, 0, 18, 8, 0, 0, 19, 5, 0, 0, 20, 4, 0, 0, 21, 4, 0, 1, 22, 4, 0, 0,
    23, 4, 0, 0, 12, 4, 0, 0, 23, 4, 0, 0, 23, 255, 0, 0x80,
};

static const EntityFunc em09_type2Actions[] = {em09_type2_init, em09_type2_move};
static const u8 em09_paletteByType[] = {2, 1, 0};
static const s8 em09_rupeeByType[] = {-1, -5, -20};
static const EntityFunc em09_normalActions[] = {
    em09_init, em09_wait, em09_appear, em09_move, em09_kuttsuki, em09_wait2,
};
static const u8 em09_hitbox[] = {0, 2, 0, 0, 0, 0, 2, 2};
static const EntityFunc em09_noHazardActions[] = {
    em09_normal, em09_damage, em09_release, EmDie, GenericConfused, EnemyVanish,
};

extern const u8 *const em09_anims[] = {em09_anim0, em09_anim1, em09_anim2, em09_anim3, em09_anim4, em09_anim5};

static const u8 em09_hurtHitbox[] = {0, 1, 6, 4, 3, 6, 3, 2};
static const s8 em09_kuttsukiZ[] = {-2, 0, 1, -1, -3};

// Per-frame update. The body runs the handler for its condition (over a pit, water or lava RunEnemyHazard,
// letting go of a clung player first); the second object just follows the body.
void Em09(Entity *e) {
    int hazard;
    u8 actionIndex;
    if (e->type2 == 0) {
        ApplyEnemyEventFlags(e);
        hazard = EnemyCheckHazard(e);
        if (hazard != 0) {
            if (e->action == 4) {
                kuttsukiReset(e);
            }
            RunEnemyHazard(e, hazard);
        } else {
            actionIndex = GetNextFunction(e);
            em09_noHazardActions[actionIndex](e);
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

// Knockback: only the shared knockback code (KnockbackMove).
void em09_release(Entity *e) {
    KnockbackMove(e);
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
        u8 altPalette[] = {4, 3, 2};
        e->spriteSettings.basePalette = altPalette[e->type];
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
    PlCancelItems(e->child);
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
    e->spriteSettings.basePalette = em09_paletteByType[e->type];
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    if (gameState.themeNo == 2) {
        u8 altPalette[] = {4, 3, 2};
        e->spriteSettings.basePalette = altPalette[e->type];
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
    playerWork[e->child->type].moveLock = 0;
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
