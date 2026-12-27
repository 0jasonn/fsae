#include "engine/functions.h"
#include "global.h"
#include "actor/object/nameplate.h"
#include "engine/effect_state.h"
#include "actor/object/option.h"
#include "engine/display_state.h"
#include "engine/multisio_save.h"

// Name plate actor (module nameplate): the plates that slide in on the option screen, with the bar of barmaster.cpp
// beside them.

extern const EntityFunc namePlate_actions[]; // namePlate_actions, indexed by e->action

// Runs the handler of the current action.
void namePlate(Entity *e) {
    namePlate_actions[e->action](e);
}

// namePlate_init, 0x0205b9c0: shows the plate (pattern and slot from type2), marks the panel as shown and creates the
// object linked to it as its child.
void namePlate_init(Entity *e) {
    e->action = 1;
    e->drawFlags.sortPriority = e->type2;
    e->timer = 0;
    e->spriteSettings.draw = 2;
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.palette = 6;
    VARS(Vars_NamePlate, e)->hideMask = 0xff;
    e->frameIndex = e->type2;
    effectState.panelShown = 1;
    e->child = GetSetWork(0x3b, 3, e->type2);
    if (e->child != NULL) {
        e->child->parent = e;
    }
}

extern const u8 namePlate_appearFrames[];  // animation flags, indexed by timer * 3 + type2
extern const u16 namePlate_appearPositions[]; // bounds for the appear animation, 4 bytes per mask
extern const u16 namePlate_movePositions[]; // bounds for the move animation, 4 bytes per index
extern const u8 namePlateSetTable[]; // namePlateSetTable, table passed to SetTblSetWorks

// Slides the plate in along path steps indexed by timer * 3 + type2 (the fourth depends on multiSioSelect.index), then
// goes on to the next action and starts the bar beside it.
void namePlate_appear(Entity *e) {
    Vars_NamePlate *vars = VARS(Vars_NamePlate, e);

    if (vars->hideMask == 0xff) {
        if (e->timer != 3) {
            if (e->timer != 4) {
                vars->hideMask = e->timer;
            }
        } else {
            { int base = (multiSioSelect.index + 1) * 3; vars->hideMask = base + e->type2; }
        }
        if (vars->hideMask != 0xff) {
            ObjAnimMoveSet(e, &namePlate_appearPositions[vars->hideMask * 2], namePlate_appearFrames[e->timer * 3 + e->type2]);
            e->timer++;
        } else {
            e->action++;
            if (e->child != NULL) {
                e->child->subAction++;
            }
        }
    }
    if (ObjAnimMoveLine(e)) {
        vars->hideMask = 0xff;
    }
}

// Shows the plate by its role (slotA, slotB or neither) and moves it to its place in the list. When panelPhase is 3 the
// plate of slotB stays and goes to namePlate_entry, the others are removed.
void namePlate_move(Entity *e) {
    u8 index;
    u8 target;

    if (effectState.slotA == e->type2) {
        index = 3;
    } else if (effectState.slotB == e->type2) {
        index = 4;
    } else {
        index = 6;
    }
    e->spriteSettings.palette = index;
    ObjAnimMoveLine(e);
    e->spriteSettings.drawList = 3;
    if (effectState.slotB == e->type2) {
        if (effectState.panelMode != 0) {
            e->spriteSettings.drawList = 0;
        }
        star_adjust(e, 0, 0xc);
    }
    if (effectState.slotA < 3) {
        return;
    }
    if (effectState.panelPhase == 3) {
        effectState.panelShown = 1;
        if (effectState.slotB != e->type2) {
            PutObjWork(e);
            return;
        }
        e->action = 3;
        e->subAction = 0;
        target = 6;
    } else {
        target = e->type2;
        if (effectState.slotB < e->type2) {
            target = (e->type2 + 3) & 0xff;
        }
    }
    if (target != VARS(Vars_NamePlate, e)->hideMask) {
        VARS(Vars_NamePlate, e)->hideMask = target;
        ObjAnimMoveSet(e, &namePlate_movePositions[target * 2], 8);
    }
}

// Once the chosen plate has moved into place, spawns namePlateSetTable and opens the new panel from the top by
// shrinking window 0, 8 lines a frame.
void namePlate_entry(Entity *e) {
    switch (e->subAction) {
    case 0:
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 1;
        if (ObjAnimMoveLine(e)) {
            e->subAction = 1;
            e->subtimer = 0x20;
            displayState.displayFlags |= 0x2e00;
            displayState.winIn = 9;
            displayState.winOut = 0x1f40 - 1;
            displayState.win0H = 0x8e8;
            displayState.win0V = 0x3180 - 0x8e8;
            displayState.blendCnt = 0x8e8 - 0xa4;
            displayState.blendAlpha = 0x8e8 - 0xdc;
            SetTblSetWorks(namePlateSetTable);
        }
        effectState.panelShown = 1;
        break;
    case 1:
        if (e->subtimer < 0x98) {
            e->subtimer += 8;
            displayState.win0V = ((u8)e->subtimer << 8) | 0x98;
        } else {
            displayState.displayFlags &= 0xdfff;
            e->subAction = 2;
        }
        effectState.panelShown = 1;
        break;
    default:
        break;
    }
    star_adjust(e, 0, 0xc);
}
