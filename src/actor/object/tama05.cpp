#include "engine/functions.h"
#include "engine/player.h"
#include "ui/stagesel_common.h"
#include "global.h"
#include "actor/object/tama04_2.h"
#include "actor/object/tama05.h"

// Actor tama05: a shot that stays on its parent until it is fired (hasshaSet; hassha = launch).

extern "C" {
void Tama05(Entity *e);
}

void tama05_init(Entity *e);
void tama05_wait(Entity *e);
void tama05_move(Entity *e);

static const EntityFunc tama05_actions[] = {tama05_init, tama05_wait, tama05_move}; // Indexed by e->action
// (x, y) step of the launch, per animationState
static const s8 tama05_hasshaOffsets[] = {0, -8, 10, -4, 0, 8, -10, -4};
static const s8 tama05_yOffsets[] = {-1, 1, 1, 1}; // Height above the parent, per animationState
static u16 tama05_wallMasks[] = {0xe, 0xe000, 0xe0, 0xe00}; // Wall flags that stop the shot, per direction quarter
static const u16 tama05_hasshaSounds[] = {101, 101, 100, 102}; // Launch sound, per type
static const u8 tama05_hitbox[] = {0, 0, 4, 1, 1, 4, 4, 4}; // hitbox of tama05

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 tama05_anim0[] = {4, 2, 0, 0, 255, 2, 0, 0, 5, 2, 0, 0, 255, 2, 0, 0x80, 0x10, 0};
static const u8 tama05_anim1[] = {2, 2, 1, 0, 255, 2, 0, 0, 3, 2, 1, 0, 255, 2, 0, 0x80, 0x10, 0};
static const u8 tama05_anim2[] = {0, 2, 0, 0, 255, 2, 0, 0, 1, 2, 0, 0, 255, 2, 0, 0x80, 0x10, 0};
static const u8 tama05_anim4[] = {6, 2, 2, 0, 255, 1, 0, 0x80, 8, 0};
static const u8 tama05_anim5[] = {7, 2, 1, 0, 255, 1, 0, 0x80, 8, 0};
static const u8 tama05_anim6[] = {6, 2, 0, 0, 255, 1, 0, 0x80, 8, 0};
static const u8 tama05_anim7[] = {7, 2, 0, 0, 255, 1, 0, 0x80, 8, 0};
static const u8 tama05_anim8[] = {6, 4, 2, 0, 7, 4, 2, 0, 8, 4, 2, 0x80, 0xc, 0};
static const u8 tama05_anim9[] = {9, 4, 1, 0, 10, 4, 1, 0, 11, 4, 1, 0x80, 0xc, 0};
static const u8 tama05_anim10[] = {6, 4, 0, 0, 7, 4, 0, 0, 8, 4, 0, 0x80, 0xc, 0};
static const u8 tama05_anim11[] = {9, 4, 0, 0, 10, 4, 0, 0, 11, 4, 0, 0x80, 0xc, 0};
static const u8 tama05_anim12[] = {6, 4, 0, 0, 7, 4, 0, 0, 8, 4, 0, 0, 9, 4, 0, 0x80, 0x10, 0};
static const u8 tama05_anim3[] = {2, 2, 0, 0, 255, 2, 0, 0, 3, 2, 0, 0, 255, 2, 0, 0x80, 0x10, 0};
extern const u8 *const tama05_anims0[] = {
    tama05_anim0, tama05_anim1, tama05_anim2, tama05_anim3, tama05_anim8, tama05_anim9, tama05_anim10, tama05_anim11,
};

extern const u8 *const tama05_anims1[] = {
    tama05_anim0, tama05_anim1, tama05_anim2, tama05_anim3, tama05_anim4, tama05_anim5, tama05_anim6, tama05_anim7,
};

extern const u8 *const tama05_anims2[] = {
    tama05_anim0, tama05_anim1, tama05_anim2, tama05_anim3, tama05_anim12, tama05_anim12, tama05_anim12,
    tama05_anim12,
};

// Removes the actor on a contact (with a hit effect for a player with status bit 0x80, and for type 3) or when its
// parent is dead; otherwise runs the current action.
void Tama05(Entity *e) {
    if (e->contactFlags & 0x80) {
        if ((e->type == 3 && e->contactFlags != 0x80) ||
            (e->contactedEntity != NULL && e->contactedEntity->objKind == 1 &&
             (playerWork[e->contactedEntity->type].statusFlags & 0x80))) {
            Entity *effect = GetSetWork(0xf, 0xd, 0);
            if (effect != NULL) {
                ObjPosCopy(e, effect);
            }
        }
        PutObjWork(e);
        return;
    }
    if (e->parent == NULL || e->parent->health != 0) {
        tama05_actions[e->action](e);
    } else {
        PutObjWork(e);
    }
}

// tama05_init, 0x0207e834. Sets the sprite, the animation from the direction, and the hitbox; a type 3 actor gets
// its own speed and damage; type2 0 starts the wait state, anything else runs hasshaSet.
void tama05_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->animationState = ((e->direction + 4) & 0x18) >> 3;
    e->hitbox = tama05_hitbox;
    if (e->type == 3) {
        e->groundFxOffsetY = 6;
        e->z.HALF.HI = -4;
        e->attackDamage = 4;
    }
    if (e->type2 == 0) {
        e->action = 1;
        ObjPosCopyOfs32(e->parent, e, 0, tama05_yOffsets[e->animationState] << 16);
        InitAnimationForceUpdate(e, e->animationState);
    } else {
        hasshaSet(e);
    }
}

// Follows the parent until its frame has bit 0 set, then lets go of it and is fired; type 3 also fires a second shot,
// turned by 6 direction steps.
void tama05_wait(Entity *e) {
    Entity *tama;
    UpdateAnimationSingleFrame(e);
    ObjPosCopyOfs32(e->parent, e, 0, tama05_yOffsets[e->animationState] << 16);
    if ((e->parent->frame & 1) == 0) {
        return;
    }
    if (e->type == 3) {
        tama = GetTamaWork(5);
        if (tama != 0) {
            tama->type = 3;
            tama->type2 = 1;
            tama->direction = (e->direction + 6) & 0x1f;
            tama->parent = e->parent;
            ObjPosCopy(e, tama);
        }
    }
    prtInfoDel(e);
    hasshaSet(e);
}

// tama05_move, 0x0207e984. Animates the actor and tests the walls: a type 3 actor copies its position to an object
// when it touched a wall, the others are removed when the wall mask of their direction is hit.
void tama05_move(Entity *e) {
    Entity *target;
    UpdateAnimationSingleFrame(e);
    tamaMove2(e);
    UpdateCollisionLayer(e);
    if (e->type != 3) {
        if ((e->wallFlags & tama05_wallMasks[e->direction >> 3]) != 0) {
            PutObjWork(e);
        }
        return;
    }
    if (e->wallFlags != 0) {
        target = GetSetWork(0xf, 0xd, 0);
        if (target != 0) {
            ObjPosCopy(e, target);
        }
        PutObjWork(e);
    }
}

// prtInfoDel (0x0207ea14): clears the parent's child link when it points back at this object (parent kind 3, id 0x13),
// and drops the parent. The empty cases 0x14 and 0x15 keep the compare chain of the original switch.
void prtInfoDel(Entity *e) {
    Entity *parent = e->parent;
    if (parent->objKind == 3) {
        switch (parent->objId) {
        case 0x13:
            if (e == parent->child) {
                parent->child = NULL;
            }
            break;
        case 0x14:
            break;
        case 0x15:
            break;
        }
    }
    e->parent = NULL;
}

// hasshaSet (0x0207ea54): launches the projectile: action 2, visible to hits (0x80), moved by the (dx, dy) step of its
// facing, detached from its parent; starts the facing animation (+4) and plays the sound of its type.
void hasshaSet(Entity *e) {
    e->action = 2;
    e->statusFlags |= 0x80;
    e->x.HALF.HI += tama05_hasshaOffsets[e->animationState * 2];
    e->y.HALF.HI += tama05_hasshaOffsets[e->animationState * 2 + 1];
    e->parent = NULL;
    InitAnimationForceUpdate(e, e->animationState + 4);
    EnqueueSFX(tama05_hasshaSounds[e->type]);
}
