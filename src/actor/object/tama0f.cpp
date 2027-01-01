#include "engine/functions.h"
#include "actor/object/tama0f.h"
#include "actor/object/tama0f_contact.h"
#include "global.h"
#include "engine/player.h"
#include "engine/entity.h"
#include "types.h"
#include "actor/enemy/em2e.h"

// Actor tama0f: the shots of a boss-like parent, one per type, including storm, fire shot and breakable ones.

extern "C" void tama0f_init(Entity *e);
void tama0f_fireshot(Entity *e);
void tama0f_post(Entity *e);
void tama0f_demo(Entity *e);

static const u8 tama0f_hitbox0[] = {0, 0, 4, 2, 2, 4, 6, 6};
static const u16 tama0f_wallMasks[] = {0xe, 0xe000, 0xe0, 0xe00}; // Wall flag per push direction
static const u8 tama0f_hitbox1[] = {0, 0, 4, 2, 2, 4, 6, 6};
static const u8 tama0f_hitbox3[] = {0, 0, 4, 2, 2, 4, 1, 1};
static const u8 tama0f_animByType[] = {8, 7, 11, 4, 4}; // Start animation, indexed by e->type2
static const u8 tama0f_wallDropWeights[] = {86, 85, 85}; // Weights of tama0f_dropItems when pushed against a wall
static const u8 tama0f_hitbox2[] = {0, 0xf8, 4, 2, 2, 4, 4, 8};
// Weights of tama0f_dropItems when pushed from two opposite sides
static const u8 tama0f_pinchDropWeights[] = {0, 0, 0x80, 0x80};
// Indexed by e->action
static const EntityFunc tama0f_actions[] = {
    tama0f_init, tama0f_storm, tama0f_fireshot, tama0f_post, tama0f_break, tama0f_demo,
};
static const u8 tama0f_dropItems[] = {1, 2, 3, 6}; // Items of a broken shot
// Indexed by e->type2
static const u8 *tama0f_hitboxes[] = {tama0f_hitbox0, tama0f_hitbox1, tama0f_hitbox2, tama0f_hitbox3};

// tama0f_contact (0x0207d1f4): runs the action, then handles a contact (bit 7 of contactFlags) for a non-zero type2.
// Contact kind 0 attaches a work object to the touching player (status bit 0x400); kind 1 spawns rupees by type2;
// kinds 4, 8 and 12 spawn rupees, an item, or damage the actor depending on type2.
void tama0f_contact(Entity *e) {
    tama0f_actions[e->action](e);
    if (e->type2 == 0) {
        return;
    }
    if (!(e->contactFlags & 0x80)) {
        return;
    }
    switch (e->contactFlags & 0x7f) {
        case 0:
            if (!(playerWork[e->contactedEntity->type].statusFlags & 0x400)) {
                Entity *child = GetSetWork(0x55, 1, 0);
                if (child != NULL) {
                    child->child = e->contactedEntity;
                    playerWork[e->contactedEntity->type].statusFlags |= 0x400;
                }
            }
            if (e->type2 == 1) {
                PutObjWork(e);
            }
            break;
        case 1:
            switch (e->type2) {
                case 1:
                    tama0f_ruppyset(e, 3);
                    PutObjWork(e);
                    break;
                case 2:
                    tama0f_ruppyset(e, 2);
                    PutObjWork(e);
                    break;
            }
            break;
        case 4:
        case 8:
        case 12:
            switch (e->type2) {
                case 3:
                    if (e->parent->action == 5) {
                        e->iframes = 0x10;
                        if (VARS(Vars_Tama0f, e)->fireTimer != 0 && e->health != 0) {
                            SoundReq(0x2d);
                            e->health -= 4;
                        } else {
                            e->health = 0;
                        }
                    }
                    break;
                case 1:
                    tama0f_ruppyset(e, 1);
                    PutObjWork(e);
                    break;
                case 2:
                    if (Random() & 0xf) {
                        ItemSet(e, 0);
                    } else {
                        ItemSet(e, 7);
                    }
                    PutObjWork(e);
                    break;
            }
            break;
    }
}


// tama0f_init, 0x0207d3cc. Initialises a tama0f projectile for its type2 variant (0 fireball, 1 homing shot, 2 wait,
// 3 scatter, 4 hidden storm) and sets the common state.
void tama0f_init(Entity *e) {
    u8 parentType;
    switch (e->type2) {
    case 0:
        e->spriteSettings.palette = e->timer + 7;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        e->speed = 0x100;
        e->direction = CalculateDirectionToEntity(e, playerWork[e->timer].entity);
        e->subtimer = 3;
        parentType = e->parent->type;
        VARS(Vars_Tama0f, e)->fireTimer = parentType;
        VARS(Vars_Tama0f, e)->unk_74 = 0;
        if (gameState.level == 1) {
            if (parentType == 4) {
                VARS(Vars_Tama0f, e)->fireTimer = 2;
            }
        } else if (parentType == 3) {
            VARS(Vars_Tama0f, e)->fireTimer = 4;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            VARS(Vars_Tama0f, e)->fireTimer = VARS(Vars_Tama0f, e)->fireTimer + gameState.playerCount;
        }
        EnqueueSFX(0x9f);
        e->groundFxOffsetY = 3;
        e->drawFlags.shadowMode = 1;
        e->spriteSettings.shadowType = 0;
        if ((Random() & 3) == 0 && e->parent != 0) {
            u16 wirelessTelopIds[] = {0x3ef, 0x3f0, 0x3f1};
            u16 telopIds[] = {0x3ef, 0x3f0, 0x3f1};
            u16 telopId;
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
                telopId = wirelessTelopIds[VARS(Vars_TamaParent, e->parent)->itemIndex];
            } else {
                telopId = telopIds[VARS(Vars_TamaParent, e->parent)->itemIndex];
            }
            TelopRequest(telopId);
            VARS(Vars_TamaParent, e->parent)->itemIndex = (VARS(Vars_TamaParent, e->parent)->itemIndex + 1) % 3;
        }
        break;
    case 1:
        e->direction = CalculateDirectionToEntity(e, playerWork[e->timer].entity);
        e->subtimer = 0x14;
        VARS(Vars_Tama0f, e)->fireTimer = 0x12c;
        e->speed = 0xc0;
        e->spriteSettings.palette = 0xb;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        EnqueueSFX(0xba);
        break;
    case 2:
        if (GetCollisionDataAtEntity(e) == 0) {
            e->subtimer = 0x3c;
            e->spriteSettings.palette = 0xb;
            e->spriteSettings.basePalette = e->spriteSettings.palette;
            e->statusFlags = e->statusFlags & 0x7f;
        } else {
            PutObjWork(e);
            return;
        }
        break;
    case 3:
        e->spriteSettings.palette = 0xb;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        e->direction = Random() & 0x1f;
        e->speed = Random() & 0x1ff;
        e->zVelocity = (Random() & 0x3ffff) | 0x10000;
        e->groundFxOffsetY = 1;
        e->spriteSettings.shadowType = 1;
        EnqueueSFX(0xbb);
        break;
    case 4:
        e->subtimer = 0x2d;
        e->speed = 0x100;
        e->groundFxOffsetY = 1;
        e->spriteSettings.palette = 0xb;
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        e->spriteSettings.shadowType = 1;
        e->statusFlags = e->statusFlags & 0x7f;
        break;
    default:
        break;
    }
    InitAnimationForceUpdate(e, tama0f_animByType[e->type2]);
    e->action = e->type2 + 1;
    e->spriteSettings.draw = 1;
    e->hitbox = tama0f_hitboxes[e->type2];
    e->layer = 0x4000;
    e->tileLo = 0x80;
    e->z.WORD = -1;
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = e->spriteSettings.oamPriority;
}

// Overlay of the storm actor (tama0f_storm)
typedef struct Vars_Tama0fStorm {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ s32 stormTimer;   // frames the storm keeps chasing the player, 0 = homing on the parent
    /* 74 */ u32 lifeCounter;  // counts up, wraps after 0x21c
} Vars_Tama0fStorm;
#define VS(e) VARS(Vars_Tama0fStorm, e)

// Overlay of the parent actor
typedef struct Vars_Tama0fParent {
    /* 00 */ u8 unk_00[0x71];
    /* 71 */ u8 stormActive;
} Vars_Tama0fParent;

// Storm shot (tama0f_storm, 0x0207d794): hops between the players when hit, then hovers and drops sparks.
void tama0f_storm(Entity *e) {
    int index;
    Entity *spawn;

    UpdateAnimationSingleFrame(e);
    if (e->contactFlags & 0x80) {
        switch (e->contactFlags & 0x7f) {
        case 1:
            e->iframes = 0xf0;
            if (VS(e)->stormTimer != 0) {
                if (e->timer == e->contactedEntity->type) {
                    index = GetRandomPlayerIndex();
                    if (index == e->timer) {
                        index = (u8)(index + 1);
                        if (index == gameState.playerCount) {
                            index = 0;
                        }
                    }
                    e->direction = CalculateDirectionToEntity(e, playerWork[index].entity);
                } else {
                    e->direction = CalculateDirectionToEntity(e, playerWork[e->timer].entity);
                }
            } else {
                index = GetRandomPlayerIndex();
                if (index == e->timer) {
                    index = (u8)(index + 1);
                    if (index == gameState.playerCount) {
                        index = 0;
                    }
                }
                e->direction = CalculateDirectionToEntity(e, playerWork[index].entity);
            }
            EnqueueSFX(0xb4);
            break;
        case 4:
        case 8:
        case 0xc:
            e->iframes = 0xf0;
            if (VS(e)->stormTimer != 0) {
                if (e->timer == e->contactedEntity->type) {
                    VS(e)->stormTimer--;
                    index = GetRandomPlayerIndex();
                    if (index == e->timer) {
                        index = (u8)(index + 1);
                        if (index == gameState.playerCount) {
                            index = 0;
                        }
                    }
                    e->timer = index;
                    e->spriteSettings.palette = (index & 0xff) + 7;
                    e->spriteSettings.basePalette = e->spriteSettings.palette;
                    if (VS(e)->stormTimer != 0) {
                        e->direction = CalculateDirectionToEntity(e, playerWork[index].entity);
                    } else {
                        e->direction = CalculateDirectionToEntity(e, e->parent);
                    }
                }
            } else {
                e->direction = CalculateDirectionToEntity(e, e->parent);
            }
            EnqueueSFX(0xb4);
            break;
        }
    }
    if (VS(e)->stormTimer == 0) {
        e->spriteSettings.palette++;
        if (e->spriteSettings.palette > 10) {
            e->spriteSettings.palette = 7;
        }
        e->spriteSettings.basePalette = e->spriteSettings.palette;
        if (e->parent->z.HALF.HI > -16) {
            if (CheckEntityOverlap(e, e->parent, 16, 16)) {
                e->parent->action = 4;
                e->parent->timer = 8;
                e->parent->subtimer = 0;
                VARS(Vars_Tama0fParent, e->parent)->stormActive = 0;
                PutObjWork(e);
                return;
            }
        }
    }
    LinearMoveUpdate(e);
    if (e->wallFlags != 0) {
        VARS(Vars_Tama0fParent, e->parent)->stormActive = 0;
        PutObjWork(e);
    }
    e->subtimer--;
    if (e->subtimer == 0) {
        e->subtimer = 3;
        spawn = GetSetWork(0x60, 0, 1);
        if (spawn != NULL) {
            spawn->spriteIndex = 0xa0;
            spawn->animIndex = 9;
            spawn->x.HALF.HI = e->x.HALF.HI;
            spawn->y.HALF.HI = e->y.HALF.HI;
            spawn->spriteSettings.palette = e->spriteSettings.palette;
            spawn->spriteSettings.drawList = e->spriteSettings.drawList;
            spawn->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
            spawn->spriteSettings.tileHi = e->spriteSettings.tileHi;
            spawn->tileLo = e->tileLo;
            spawn->drawFlags.sortPriority = 0;
        }
    }
    VS(e)->lifeCounter++;
    if (VS(e)->lifeCounter > 0x21c) {
        VS(e)->lifeCounter = 0;
    }
}

// tama0f_fireshot, 0x0207db04. Counts down the fire timer and removes the actor at zero. Each time the subtimer runs
// out it aims at the player (timer is the player number) and restarts the subtimer.
void tama0f_fireshot(Entity *e) {
    s32 fireTimer;
    u8 subtimer;
    if (e->parent->action == 4) {
        PutObjWork(e);
        return;
    }
    fireTimer = VARS(Vars_Tama0f, e)->fireTimer;
    VARS(Vars_Tama0f, e)->fireTimer = fireTimer - 1;
    if (fireTimer != 0) {
        UpdateAnimationSingleFrame(e);
        MoveDir(e);
        subtimer = e->subtimer;
        e->subtimer = subtimer - 1;
        if (subtimer == 0) {
            e->direction = CalculateDirectionToEntity(e, playerWork[e->timer].entity);
            e->subtimer = 0x14;
        }
    } else {
        PutObjWork(e);
    }
}

// Removed when the parent enters action 4. Animation 6 ends the actor on frame bit 7; else after the subtimer starts
// animation 5 with its hit box (from animation 0xb) or animation 6.
void tama0f_post(Entity *e) {
    u8 state;
    u8 subtimer;
    if (e->parent->action == 4) {
        PutObjWork(e);
        return;
    }
    UpdateAnimationSingleFrame(e);
    state = e->animIndex;
    if (state == 6) {
        if ((e->frame & 0x80) != 0) {
            PutObjWork(e);
        }
        return;
    }
    subtimer = e->subtimer;
    e->subtimer = subtimer - 1;
    if (subtimer != 0) {
        return;
    }
    if (state == 0xb) {
        e->statusFlags = e->statusFlags | 0x80;
        e->subtimer = 0x78;
        InitAnimationForceUpdate(e, 5);
        EnqueueSFX(0xb6);
        return;
    }
    e->statusFlags = e->statusFlags & 0x7f;
    InitAnimationForceUpdate(e, 6);
}

// Falls, then can be pushed by raised shields; pushed against a wall or from two opposite sides it breaks and drops
// items. Also breaks when the parent's action is below 4. opt_loop_invariants is off: it fixes the register roles of
// the loop constants.
#pragma opt_loop_invariants off
void tama0f_break(Entity *e) {
    u8 i = 0;
    u8 pick;
    e->subtimer = 0;
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x2000)) {
        LinearMoveUpdate(e);
        return;
    }
    if (e->health != 0) {
        if (e->parent->action < 4) {
            e->statusFlags = 0;
            e->health = 0;
            InitAnimationForceUpdate(e, 10);
            return;
        }
        for (i = 0; i < gameState.playerCount; i++) {
            PlayerData *p = &playerWork[i];
            if (p->shieldStatus != 0 && CheckOverlapFacing(p->entity, e, 0xb, 0xa)) {
                e->direction = (p->entity->animationState & 6) << 2;
                e->speed = p->entity->speed;
                e->subtimer = e->subtimer | (u8)(1 << (p->entity->animationState >> 1));
                LinearMoveUpdate(e);
            }
        }
        i = 0;
        if (e->subtimer == 0) {
            return;
        }
        if ((e->subtimer & 0xa) == 0xa) {
            e->health = 0;
            pick = GetWeightedRandomIndex((u32)tama0f_pinchDropWeights);
        } else if ((e->subtimer & 5) == 5) {
            e->health = 0;
            pick = GetWeightedRandomIndex((u32)tama0f_pinchDropWeights);
        } else {
            for (i = 0; i < 4; i++) {
                if ((e->subtimer & (1 << i)) && (e->wallFlags & tama0f_wallMasks[i])) {
                    e->health = 0;
                    pick = GetWeightedRandomIndex((u32)tama0f_wallDropWeights);
                }
            }
        }
        if (e->health != 0) {
            return;
        }
        e->statusFlags = 0;
        tama0f_ruppyset(e, tama0f_dropItems[pick]);
        InitAnimationForceUpdate(e, 10);
        EnqueueSFX(0xac);
    } else if (e->animIndex == 10) {
        if ((e->frame & 0x80) != 0) {
            PutObjWork(e);
        }
    } else {
        e->statusFlags = 0;
        InitAnimationForceUpdate(e, 10);
        EnqueueSFX(0xac);
    }
}

// tama0f_demo, 0x0207de68. While subAction is set it falls and removes the actor on landing. Otherwise it counts the
// subtimer down, follows the parent's height and, when it is directly above the parent, faces it.
void tama0f_demo(Entity *e) {
    u8 subAction;
    u8 subtimer;
    UpdateAnimationSingleFrame(e);
    subAction = e->subAction;
    if (subAction != 0) {
        if (UpdateGravity(e, 0x2000) != 0) {
            return;
        }
        PutObjWork(e);
        return;
    }
    subtimer = e->subtimer;
    e->subtimer = subtimer - 1;
    if (subtimer != 0) {
        if (e->z.HALF.HI > e->parent->z.HALF.HI) {
            e->z.HALF.HI = e->z.HALF.HI - 1;
        } else if (VARS(Vars_TamaParent, e->parent)->parentState == 4) {
            if (em2e_type4Hidden != 0) {
                e->subAction = subAction + 1;
            }
        }
        if (e->x.HALF.HI == e->parent->x.HALF.HI && e->y.HALF.HI == e->parent->y.HALF.HI + 8) {
            e->direction = ObjGetDir2(e, e->parent, 0, 8);
            MoveDir(e);
        }
    } else {
        PutObjWork(e);
    }
}

// tama0f_ruppyset, 0x0207df44. Spawns an item of the given kind and marks it with type2 1.
// The original debug name is ruppyset(OBJ_WORK_*, unsigned char); the symbols.txt name is kept.
void tama0f_ruppyset(Entity *e, u8 kind) {
    Entity *item = ItemSet(e, kind);
    if (item != 0) {
        item->type2 = 1;
    }
}
