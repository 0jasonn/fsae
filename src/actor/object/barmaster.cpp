#include "engine/functions.h"
#include "global.h"

// Bar master and bar slave actors (module barmaster): the pieces of the bar that slides out beside a name plate.

extern const EntityFunc barMaster_actions[]; // barMaster_actions, indexed by e->action
#include "engine/effect_state.h"

void namelPosSync(Entity *e);
void slavePosSync(Entity *e);

// Bar master, the first piece of the bar: runs the handler of the current action.
void barMaster(Entity *e) {
    barMaster_actions[e->action](e);
}

// Sets up the piece (frame 0x11, draw list 3), still hidden, and places it by its name plate (parent).
void barMaster_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.oamPriority = 3;
    e->spriteSettings.drawList = 3;
    e->drawFlags.sortPriority = 1;
    e->subtimer = 0;
    e->frameIndex = 0x11;
    namelPosSync(e);
}

// Waits until the name plate sets subAction, then shows itself and creates the two bar pieces that follow it (barSlave,
// set object 0x3b type 4).
void barMaster_wait(Entity *e) {
    Entity *child;
    Entity *second;

    effectState.panelShown = 1;
    namelPosSync(e);
    if (e->subAction == 0) {
        return;
    }
    e->spriteSettings.draw = 2;
    e->action++;
    child = GetSetWork(0x3b, 4, e->type2);
    e->child = child;
    if (child == NULL) {
        return;
    }
    child->parent = e;
    e->child->child = e->parent;
    second = GetSetWork(0x3b, 4, e->type2);
    if (second != NULL) {
        second->parent = e->child;
        second->child = e->parent;
        second->unk_16 = 1;
    }
}

// Slides the bar out by 8 pixels a frame up to 0x88. Hidden while panelState selects its slot (type2); removed once
// panelPhase is 3.
void barMaster_move(Entity *e) {
    if (e->subtimer < 0x88) {
        e->subtimer += 8;
        effectState.panelShown = 1;
    }
    namelPosSync(e);
    e->spriteSettings.draw = ((effectState.panelState & 3) == e->type2) ? 0 : 2;
    if (effectState.panelPhase == 3) {
        PutObjWork(e);
    }
}

// Puts the first bar piece subtimer + 0x10 pixels right of its name plate and 0x14 below; without a plate, off screen.
void namelPosSync(Entity *e) {
    if (e->parent == NULL) {
        e->y.HALF.HI = 0xd0;
        return;
    }
    ObjPosCopy(e->parent, e);
    e->x.HALF.HI += e->subtimer + 0x10;
    e->y.HALF.HI += 0x14;
}

// Following piece of the bar: sets itself up on the first frame, then follows the piece in front. Hidden and removed
// like the first piece.
void barSlave(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.oamPriority = 3;
        e->spriteSettings.draw = 2;
        e->spriteSettings.drawList = 3;
        e->drawFlags.sortPriority = 0;
        e->frameIndex = (e->unk_16 != 0) ? 0xf : 0x10;
    }
    slavePosSync(e);
    e->spriteSettings.draw = ((effectState.panelState & 3) == e->type2) ? 0 : 2;
    if (effectState.panelPhase == 3) {
        PutObjWork(e);
    }
}

// Places the piece 0x30 pixels left of the piece in front (parent), but no further left than 0x10 right of the name
// plate (child).
void slavePosSync(Entity *e) {
    if (e->parent == NULL || e->child == NULL) {
        e->y.HALF.HI = 0xd0;
        return;
    }
    ObjPosCopy(e->parent, e);
    e->x.HALF.HI -= 0x30;
    if (e->child->x.HALF.HI + 0x10 > e->x.HALF.HI) {
        e->x.HALF.HI = e->child->x.HALF.HI + 0x10;
    }
}
