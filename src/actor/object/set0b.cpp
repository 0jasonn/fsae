#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"
#include "game/savemedia.h"
#include "engine/frame_counter.h"

// Set0b actor (module set0b): the item that the other set actors show and give.

void set00itemSetEntry(Entity *e);
void set0b_wait(Entity *e);
void set0b_move(Entity *e);
void set0b_lift(Entity *e);

static EntityFunc set0b_actions[] = {set00itemSetEntry, set0b_wait, set0b_move, set0b_lift}; // handler of every action

// Set object 0x0b: runs the handler of the current action.
void set0b_dispatch(Entity *e) {
    set0b_actions[e->action](e);
}

// First action: calls set00itemSet.
void set00itemSetEntry(Entity *e) {
    set00itemSet(e);
}

// Row of the item table: the animation of the item type
typedef struct SetItemInfo {
    u16 animation;
    u16 unk_02;
} SetItemInfo;

extern SetItemInfo set00_itemInfoTable[];

// set00itemSet, 0x02057e74: takes the priority and palette bits of the entity it came from, starts the animation of the
// item type and goes to the next action.
void set00itemSet(Entity *e) {
    SetItemInfo *info = &set00_itemInfoTable[e->type];

    e->spriteSettings.draw = 0;
    e->spriteSettings.drawList = e->contactedEntity->spriteSettings.drawList;
    e->spriteSettings.oamPriority = e->contactedEntity->spriteSettings.oamPriority;
    e->action++;
    InitAnimationForceUpdate(e, e->animationState = info->animation);
    e->timer = 0x24;
}

// Waits, then shows the item.
void set0b_wait(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->spriteSettings.draw = 1;
    e->timer = 0x20;
    e->action++;
}

// Gives the item to the player that got it (contactedEntity).
void set0b_itemAdd(Entity *e) {
    SetItemAdd(e, e->contactedEntity);
}

// Rises for 0x20 frames, then jumps above the player, gives the item and holds it for 0x3c frames.
void set0b_move(Entity *e) {
    if ((frameCounter.frame & 1) != 0) {
        e->z.HALF.HI--;
    }
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->timer = 0x3c;
    e->x.HALF.HI = e->contactedEntity->x.HALF.HI;
    e->y.HALF.HI = e->contactedEntity->y.HALF.HI + 1;
    e->z.HALF.HI = 0x3c - 0x4f;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 1;
    set0b_itemAdd(e);
    e->action++;
}

// Keeps the item above the player until the timer runs out, then removes it.
void set0b_lift(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}
