#include "engine/functions.h"
#include "actor/object/tama08.h"
#include "engine/player.h"
#include "global.h"

// Actor tama08: a shot that sticks in walls or bounces off what it hits; also tama09.

void tama08_move(Entity *e);
void tama08_sasari(Entity *e);
void tama08_kokin(Entity *e);
void tama08_normal(Entity *e);
void tama08_damage(Entity *e);

// Indexed by e->action
static const EntityFunc tama08_normalActions[] = {tama08_init, tama08_wait, tama08_move, tama08_sasari, tama08_kokin};
static const u8 tama08_hitboxVertical[] = {0, 0, 0, 0, 0, 4, 4, 2}; // Hit box with direction bit 3 clear
// Indexed by GetObjNextFunction()
static const EntityFunc tama08_actions[] = {tama08_normal, tama08_damage, PutObjWork, PutObjWork, PutObjWork};
static const u8 tama08_hitboxHorizontal[] = {0, 0, 4, 0, 0, 0, 2, 4}; // Hit box with direction bit 3 set

// Tama08, 0x0207f84c. Runs the state table entry that GetObjNextFunction picks.
void Tama08(Entity *e) {
    tama08_actions[GetObjNextFunction(e)](e);
}

// tama08_normal, 0x0207f874. Runs the action of the current state.
void tama08_normal(Entity *e) {
    tama08_normalActions[e->action](e);
}

// tama08_damage, 0x0207f890. A contact with exactly 0x80 removes the actor; otherwise it is bounced: action 4, the
// direction flipped by 0x10 and the speed and the z velocity set.
void tama08_damage(Entity *e) {
    if (e->contactFlags == 0x80) {
        PutObjWork(e);
        return;
    }
    e->action = 4;
    e->direction = e->direction ^ 0x10;
    e->speed = 0x80;
    e->zVelocity = 0x12000;
    e->statusFlags = 0;
    InitAnimationForceUpdate(e, 8);
}

// Sets the initial state, animation and hitbox from the actor's direction.
void tama08_init(Entity *e) {
    u32 spriteWord;

    e->action = 1;
    e->timer = 8;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    spriteWord = *(u32 *)&e->spriteSettings;
    if ((e->direction & 0x8) != 0) {
        if ((e->direction & 0x10) == 0) {
            spriteWord = spriteWord | 4;
            *(u32 *)&e->spriteSettings = spriteWord;
        }
        e->animationState = 1;
        e->hitbox = tama08_hitboxHorizontal;
    } else {
        if ((e->direction & 0x10) != 0) {
            spriteWord = spriteWord | 8;
            *(u32 *)&e->spriteSettings = spriteWord;
        }
        e->animationState = 2;
        e->hitbox = tama08_hitboxVertical;
    }
    InitAnimationForceUpdate(e, e->animationState);
}

// Detaches after the timer expires. Removes the actor if its parent has picked a different child.
void tama08_wait(Entity *e) {
    Entity *parent = e->parent;

    if (parent != NULL && parent->child != e) {
        PutObjWork(e);
        return;
    }
    e->timer = e->timer - 1;
    if (e->timer != 0) {
        return;
    }
    e->action = 2;
    e->statusFlags = e->statusFlags | 0x80;
    e->layer = e->layer & 0xcfff;
    UpdateSpriteForCollisionLayer(e);
    if (e->parent != NULL) {
        e->parent->child = NULL;
    }
}

typedef struct Vars_Tama09 {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u8 parentObjId;   // copied from the parent when the actor starts
    /* 71 */ u8 parentObjKind; // copied from the parent when the actor starts
} Vars_Tama09;

// Flies; when it is blocked it sticks in the wall for 30 frames.
void tama08_move(Entity *e) {
    if (tamaMove3(e) == 0) {
        e->action = 3;
        e->timer = 0x1e;
        e->statusFlags = 0;
        InitAnimationForceUpdate(e, e->animationState + 2);
    } else {
        UpdateCollisionLayer(e);
    }
}

// Counts the timer down and removes the actor when it runs out
void tama08_sasari(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer = e->timer - 1;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}

// Moves the actor with gravity and removes it once it lands
void tama08_kokin(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    PutObjWork(e);
}

// A hit box for its parent: when it is touched and the parent has no hit frames, gives the parent some (iframes 0xf4).
// Removed once the parent is gone.
void Tama09(Entity *e) {
    Entity *parent;

    parent = e->parent;
    if (e->action == 0) {
        e->action = 1;
        e->statusFlags = e->statusFlags | 0x20;
        VARS(Vars_Tama09, e)->parentObjId = parent->objId;
        VARS(Vars_Tama09, e)->parentObjKind = parent->objKind;
    }
    if (parent->next == NULL) {
        PutObjWork(e);
        return;
    }
    if ((e->contactFlags & 0x80) == 0) {
        return;
    }
    if (parent->iframes == 0) {
        parent->iframes = 0xf4;
    }
}
