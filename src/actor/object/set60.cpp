#include "engine/functions.h"
#include "global.h"
#include "actor/object/set58.h"

// Actor set60: a general effect picture that can blink, time out and follow another entity.

void set60_init(Entity *e);
void set60_move(Entity *e);

static EntityFunc set60_actions[] = {set60_init, set60_move}; // indexed by e->action

// Runs the handler of the current action. (Provisional name.)
void Set60(Entity *e) {
    set60_actions[e->action](e);
}

// Shows the current animation.
void set60_init(Entity *e) {
    e->action++;
    e->spriteSettings.draw = 1;
    InitAnimationForceUpdate(e, e->animIndex);
}

// Animates (type 0), blinks (type2 not 0) and follows child. It ends with the timer, or with timer 0 at the end of the
// animation; timer bit 7 keeps it.
void set60_move(Entity *e) {
    Entity *child;

    if (e->type == 0) {
        UpdateAnimationSingleFrame(e);
    }
    if (e->type2 != 0) {
        e->spriteSettings.draw = e->spriteSettings.draw ^ 1;
    }
    if (!(e->timer & 0x80)) {
        if (e->timer != 0) {
            e->timer--;
            if (e->timer == 0) {
                PutObjWork(e);
            }
        } else if (e->frame & 0x80) {
            PutObjWork(e);
        }
    }
    child = e->child;
    if (child == NULL) {
        return;
    }
    e->x.WORD = child->x.WORD;
    e->y.WORD = child->y.WORD;
    e->z.WORD = child->z.WORD;
}
