#include "engine/functions.h"
#include "global.h"
#include "actor/object/set53_move3.h"
#include "actor/object/set53_move2.h"

// set53_init, 0x02070758: a seat with type2 set goes straight on to the move state; otherwise it takes its
// animation state from its type, remembers where it stands, and links itself with its hull object.
void set53_init(Entity *e) {
    Entity *hull;
    Vars_Set53Hull *v = VARS(Vars_Set53Hull, e);

    UpdateSpriteForCollisionLayer(e);
    e->spriteSettings.draw = 1;
    e->action++;
    v->distance = 0;
    if (e->type2 != 0) {
        e->action++;
        set53_move2(e);
        return;
    }
    v->savedX = e->x.HALF.HI;
    e->animationState = e->type;
    e->drawFlags.sortPriority = 1;
    e->timer = e->subtimer = 0xff;
    if (e->animationState & 0xfb) {
        e->hitbox = set53_hitboxHorizontal;
    } else {
        e->hitbox = set53_hitboxVertical;
    }
    v->savedY = e->y.HALF.HI;
    v->savedDirection = e->animationState;
    v->cell = GetCellKindAtEntity(e);
    InitAnimationForceUpdate(e, e->animationState);
    hull = GetSetWork(0x53, 0, 1);
    e->child = hull;
    if (hull != NULL) {
        hull->animationState = e->animationState;
        e->child->parent = e;
    } else {
        PutObjWork(e);
    }
}
