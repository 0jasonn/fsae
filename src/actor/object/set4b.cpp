#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"

// Actor set4b: the number of keys a player holds, shown above that player.

extern const EntityFunc set4b_actions[]; // state table indexed by e->action

// Runs the handler of the current action. (Provisional name.)
void Set4b(Entity *e) {
    set4b_actions[e->action](e);
}

// Starts the picture for the number of keys held by the player in contactedEntity; timer keeps that number.
void set4b_init(Entity *e) {
    e->action++;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 0;
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = gameState.keys[e->contactedEntity->type];
    InitAnimationForceUpdate(e, e->timer - 1);
}

// Stays above the player, hidden during their animations 0xa9 and 0xad. Follows the key count and removes itself when
// it is no longer 1 to 4.
void set4b_move(Entity *e) {
    Entity *parent = e->contactedEntity;
    s32 flag = 1;
    s32 step;
    s32 index;

    e->x.HALF.HI = parent->x.HALF.HI;
    e->y.HALF.HI = parent->y.HALF.HI;
    e->z.HALF.HI = parent->z.HALF.HI - 0x12;
    if (parent->animIndex != 0xa9 && parent->animIndex != 0xad) {
        flag = 0;
    }
    e->spriteSettings.draw = !flag;
    step = gameState.keys[e->contactedEntity->type];
    if (e->timer == step) {
        return;
    }
    e->timer = step;
    index = step & 0xff;
    switch (index) {
    case 1:
    case 2:
    case 3:
    case 4:
        InitAnimationForceUpdate(e, index - 1);
        return;
    default:
        PutObjWork(e);
        return;
    }
}
