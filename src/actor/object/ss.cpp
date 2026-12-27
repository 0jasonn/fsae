#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Panel and cursor actors of the stage select (ss).

// Shows the panel on the first frame, then animates it.
void ss_panel(Entity *e) {
    if (e->action == 0) {
        u8 nextAction = e->action + 1;

        e->action = nextAction;
        e->spriteSettings.draw = 2;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
        set_pos(e);
        InitAnimationForceUpdate(e, e->type);
    } else {
        UpdateAnimationSingleFrame(e);
    }
}

// Runs the handler of the current action.
void ss_cursor(Entity *e) {
    ssCursorTable[e->action](e);
}

// Sets the cursor up at the current entry, still hidden, with its child (set actor 0x46).
void ss_cur_init(Entity *e) {
    u8 nextAction = e->action + 1;

    e->action = nextAction;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 1;
    e->unk_16 = KNIFE_CURSOR_INDEX();
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
    ObjAnimMoveSet(e, &ssCurAnimBoundsA[KNIFE_CURSOR_INDEX() * 2], 1);
    e->spriteSettings.draw = 0;
    e->child = GetSetWork(0x46, 0x14, 0);
    e->child->parent = e;
}

// Slides the cursor when the entry changes; once it has arrived shows the child for entries 1 to 5.
void ss_cur_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->spriteSettings.draw = 1;
    if (e->unk_16 != KNIFE_CURSOR_INDEX()) {
        e->unk_16 = KNIFE_CURSOR_INDEX();
        ObjAnimMoveSet(e, &ssCurAnimBoundsB[KNIFE_CURSOR_INDEX() * 2], 0x18);
        e->child->spriteSettings.draw = 0;
    }
    if (ObjAnimMoveLine(e) == 0) {
        return;
    }
    if (KNIFE_CURSOR_INDEX() == 0) {
        return;
    }
    if (KNIFE_CURSOR_INDEX() < 6) {
        e->child->spriteSettings.draw = 1;
    }
}
