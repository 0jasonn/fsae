#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "actor/object/setdisp.h"

// Actor tama0c: an object that waits, falls and is removed when it reaches the ground.

void tama0c_init(Entity *e);
void tama0c_fall(Entity *e);
void tama0c_remove(Entity *e);

static const EntityFunc tama0c_actions[] = {tama0c_init, tama0c_fall, tama0c_remove}; // Indexed by e->action
static const u8 tama0c_hitbox[] = {0, 0, 4, 2, 2, 4, 6, 6};

// Tama0c, 0x0207cd98. Runs the action of the current state.
void Tama0c(Entity *e) {
    tama0c_actions[e->action](e);
}

// tama0c_init, 0x0207cdb4. Advances the action and sets the sprite level, timer, drop height, hitbox and layer.
void tama0c_init(Entity *e) {
    e->action++;
    e->timer = 0x1e;
    e->spriteSettings.palette++;
    e->spriteSettings.basePalette = e->spriteSettings.palette;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 4;
    e->z.HALF.HI = -0x3c;
    e->hitbox = tama0c_hitbox;
    e->layer = 0x4000;
    e->tileLo = 0x80;
    InitAnimationForceUpdate(e, 7);
}

// tama0c_fall, 0x0207ce40. Counts the timer down, then falls until the gravity update reports the ground; a type 0
// actor plays its effect before it is removed, others just advance their type.
void tama0c_fall(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    if (e->type != 0) {
        e->type++;
    } else {
        EffectSet(e, 0xd, 0);
    }
    PutObjWork(e);
}

// tama0c_remove, 0x0207ce9c. Removes the actor.
void tama0c_remove(Entity *e) {
    PutObjWork(e);
}
