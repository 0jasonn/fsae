#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Actor tama0a: a shooting effect on the parent that makes the shots.

void tama0a_init(Entity *e);
void tama0a_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 tama0a_anim0[] = {
    0, 4, 0, 0, 1, 4, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 3, 3, 0, 0, 2, 3, 0, 0,
    3, 3, 0, 0, 4, 3, 0, 0, 5, 3, 0, 0, 6, 3, 0, 0, 7, 3, 0, 0, 8, 3, 0, 0,
    9, 3, 0, 0, 10, 3, 0, 0, 11, 3, 0, 0, 12, 3, 0, 0, 13, 3, 0, 0, 14, 3, 0, 0,
    11, 3, 0, 0, 12, 3, 0, 0, 13, 3, 0, 0, 14, 3, 0, 0, 11, 3, 0, 0, 12, 3, 0, 0,
    13, 3, 0, 0, 14, 3, 0, 1, 14, 255, 0, 0x80,
};
extern const u8 *const tama0a_anims[] = {tama0a_anim0};

static const EntityFunc tama0a_actions[] = {tama0a_init, tama0a_move}; // Indexed by e->action

// Tama0a, 0x0207c974. Runs the action while the parent is alive (its health byte is nonzero), otherwise removes it.
void Tama0a(Entity *e) {
    if (e->parent->health != 0) {
        tama0a_actions[e->action](e);
    } else {
        PutObjWork(e);
    }
}

// tama0a_init, 0x0207c9a8. Copies the parent's sprite settings and position, then starts the first action.
void tama0a_init(Entity *e) {
    Entity *parent = e->parent;
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = parent->spriteSettings.oamPriority;
    e->spriteSettings.drawList = parent->spriteSettings.drawList;
    ObjPosCopyOfs32(parent, e, 0, 1);
    InitAnimationForceUpdate(e, 0);
    EnqueueSFX(0x9c);
}

// tama0a_move, 0x0207ca34. Follows the parent, runs the animation and, when the frame bit 0 is set on a type 0
// actor, spawns or moves the matching child. Removes the actor when frame bit 7 is set.
void tama0a_move(Entity *e) {
    Entity *other;
    ObjPosCopyOfs32(e->parent, e, 0, 1);
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 1) != 0 && e->type == 0) {
        u8 kind = e->type2;
        e->frame = 0;
        if (kind == 0) {
            other = GetTamaWork(0xb);
            if (other != 0) {
                ObjPosCopy(e, other);
            }
        } else {
            other = GetTamaWork(0x11);
            if (other != 0) {
                Entity *aim;
                ObjPosCopy(e, other);
                other->parent = e->parent;
                other->y.HALF.HI -= 0x1a;
                other->type = 1;
                other->type2 = 1;
                aim = EmGetAimPl();
                other->direction = GetFacingDirection(e, aim);
                other->timer = aim->type;
                EnqueueSFX(0xb5);
            }
        }
    }
    if ((e->frame & 0x80) != 0) {
        PutObjWork(e);
    }
}
