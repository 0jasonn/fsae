#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"

// Set actor helpers (module set). Address -> name:
//   0x02057ca8 set0a_init (original name)
//   0x02057ccc set0a_wait (original name)
//   0x02057e4c set_runAction (provisional, dispatches e->action through set0b_actions)
//   0x02057e68 set00itemSetEntry (provisional, tail call to set00itemSet)
//   0x02057e74 set00itemSet (original name)
//   0x02057ef4 set0b_wait (original name)
//   0x02057f30 set0b_itemAdd (provisional, tail call to SetItemAdd with e->contactedEntity)
//   0x02057fcc set0b_lift (original name)
//   0x02057fec Set0c (original name)

void set_runAction(Entity *e) {
    set0b_actions[e->action](e);
}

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

// Set actor helpers (module set). Address -> name:
//   0x02057ca8 set0a_init (original name)
//   0x02057ccc set0a_wait (original name)
//   0x02057e4c set_runAction (provisional, dispatches e->action through set0b_actions)
//   0x02057e68 set00itemSetEntry (provisional, tail call to set00itemSet)
//   0x02057ef4 set0b_wait (original name)
//   0x02057f30 set0b_itemAdd (provisional, tail call to SetItemAdd with e->contactedEntity)
//   0x02057fcc set0b_lift (original name)
//   0x02057fec Set0c (original name)

void set0b_wait(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->spriteSettings.draw = 1;
    e->timer = 0x20;
    e->action++;
}

void set0b_itemAdd(Entity *e) {
    SetItemAdd(e, e->contactedEntity);
}
