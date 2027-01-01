#include "engine/functions.h"
#include "global.h"
#include "engine/blend_request.h"
#include "engine/map_state.h"
#include "actor/object/zfade.h"
#include "actor/object/nameplate.h"
#include "engine/effect_state.h"
#include "actor/object/option.h"
#include "engine/display_state.h"
#include "engine/multisio_save.h"
#include "actor/object/object_handlers.h"
#include "sdk/mi/mi_uncompress.h"
#include "actor/object/moji.h"
#include "engine/irq.h"

// Option screen actors: the dispatcher of the effect types, the name plates that slide in with
// the bar beside them (barMaster, barSlave), and the option panel (the actors of the panel window, the mini panels, the
// background changes, the cursors and stars, the dialog boxes and the guides; their shared state is in effectState).

void mode_init(Entity *e);
void mode_wait(Entity *e);
void mode_out(Entity *e);
void mode_in(Entity *e);
void barMaster_init(Entity *e);
void barMaster_wait(Entity *e);
void barMaster_move(Entity *e);
void copy_init(Entity *e);
void copy_move(Entity *e);
void copy_hide(Entity *e);
void namePlate_appear(Entity *e);
void namePlate_move(Entity *e);
void namePlate_entry(Entity *e);
void open_init(Entity *e);
void barMaster(Entity *e);
void barSlave(Entity *e);
void win_open(Entity *e);
void panel_copy(Entity *e);
void option_nop(Entity *e);
void panel_mode(Entity *e);
void moji_cursor(Entity *e);
void change_panel(Entity *e);
void entry_cursor(Entity *e);
void star_cursor(Entity *e);
void langStar(Entity *e);
void optionGuide(Entity *e);

static const u16 option_dialogPositions[][2] = {{88, 64}, {88, 80}, {88, 104}}; // dialog position {x, y} by slot
static EntityFunc panel_copy_actions[] = {copy_init, copy_appear, copy_move, copy_hide}; // indexed by e->action
// Where a dialog slides in from, {x, y} by slot
static const u16 option_dialogStartPositions[][2] = {{255, 32}, {255, 64}, {255, 96}};
// Frames of each appear step, indexed by timer * 3 + type2
static const u8 namePlate_appearFrames[] = {36, 28, 20, 10, 10, 10, 8, 8, 8, 10, 16, 24, 10, 16, 24, 10, 16, 24};
static const u8 option_guideY[] = {0x50, 0x70, 0x90, 0xc0}; // y of the used-save mark by slot

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 option_anim0[] = {36, 24, 0, 0, 37, 24, 0, 0x80, 8, 0};
static const u8 option_anim1[] = {18, 8, 0, 0, 19, 8, 0, 0, 20, 8, 0, 0, 19, 8, 0, 0x80, 0x10, 0};
static const u8 option_anim2[] = {
    21, 8, 0, 0, 22, 8, 0, 0, 23, 8, 0, 0, 21, 8, 0, 0, 22, 8, 0, 0, 23, 8, 0, 0,
    24, 8, 0, 0, 25, 8, 0, 0, 26, 8, 0, 0, 27, 8, 0, 0x80, 0x28, 0,
};
static const u8 option_anim3[] = {12, 32, 0, 0, 13, 32, 0, 0x80, 8, 0};
static const u8 option_anim4[] = {
    54, 4, 0, 0, 55, 4, 0, 0, 56, 4, 0, 0, 57, 4, 0, 0, 58, 4, 0, 0, 59, 4, 0, 0,
    60, 4, 0, 0, 61, 4, 0, 0x80, 0x20, 0,
};
static const u8 option_anim5[] = {
    62, 4, 0, 0, 63, 4, 0, 0, 64, 4, 0, 0, 65, 4, 0, 0, 66, 4, 0, 0, 67, 4, 0, 0,
    68, 4, 0, 0, 69, 4, 0, 0x80, 0x20, 0,
};
static const u8 option_anim6[] = {
    38, 4, 0, 0, 39, 4, 0, 0, 40, 4, 0, 0, 41, 4, 0, 0, 42, 4, 0, 0, 43, 4, 0, 0,
    44, 4, 0, 0, 45, 4, 0, 0x80, 0x20, 0,
};
static const u8 option_anim7[] = {
    46, 4, 0, 0, 47, 4, 0, 0, 48, 4, 0, 0, 49, 4, 0, 0, 50, 4, 0, 0, 51, 4, 0, 0,
    52, 4, 0, 0, 53, 4, 0, 0x80, 0x20, 0,
};

// {x, y} pairs for the appear steps
static const u16 namePlate_appearPositions[] = {
    64, 60, 144, 20, 16, 20,
    14, 18, 16,  82, 16, 114,
    16, 18, 14,  50, 16, 114,
    16, 18, 16,  50, 14, 82,
};
static s8 entry_z_table[] = {0, 1, 2, 3, 3, 2, 1, 0}; // z offsets for entry_cursor
static EntityFunc win_open_actions[] = {open_init, open_idle, open_move}; // indexed by e->action

extern const u8 *const option_anims[] = {
    option_anim0, option_anim1, option_anim2, option_anim3, option_anim4, option_anim5, option_anim6, option_anim7,
};

static EntityFunc barMaster_actions[] = {barMaster_init, barMaster_wait, barMaster_move}; // indexed by e->action
// Set table of the panel opened from a name plate
static u8 namePlateSetTable[] = {
    0x3b, 9,   0, 0,    0,
    0x3b, 0xa, 0, 0x28, 0x88,
    0x3b, 0xa, 1, 0x50, 0x88,
    0x3b, 0xa, 2, 0x78, 0x88,
    0x3b, 0xa, 3, 0xa0, 0x88,
    0x3b, 0xa, 4, 0xc8, 0x88,
    0x3b, 0xb, 0, 0,    0,
    0,
};
static EntityFunc panel_mode_actions[] = {mode_init, mode_wait, mode_out, mode_in}; // indexed by e->action
// Indexed by e->type
static EntityFunc zfade_typeHandlers[] = {
    namePlate, langCursor, option_dialog, barMaster, barSlave, win_open, panel_copy, option_nop, panel_mode,
    moji_cursor, change_panel, entry_cursor, NULL, star_cursor, langStar, optionGuide,
};
// Indexed by e->action
static EntityFunc namePlate_actions[] = {namePlate_init, namePlate_appear, namePlate_move, namePlate_entry};
// Animation bytes by panel phase, two per mini panel
static const u8 option_copyAppearTable[][6] = {
    {0xa0, 3, 0xa0, 5, 0xc0, 7}, {0xa0, 5, 0xa0, 7, 0xc0, 7}, {0xc0, 7, 0xc0, 7, 0xa0, 7},
    {0xc0, 7, 0xc0, 7, 0xc0, 7},
};
// {x, y} pairs for the list places
static const u16 namePlate_movePositions[] = {14, 18, 14, 50, 14, 82, 16, 18, 16, 82, 16, 114, 14, 14};

// Runs the handler of the effect's type.
void zfadeDispatch(Entity *e) {
    zfade_typeHandlers[e->type](e);
}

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
            ObjAnimMoveSet(e, &namePlate_appearPositions[vars->hideMask * 2],
                           namePlate_appearFrames[e->timer * 3 + e->type2]);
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

// Panel window: switches to open_idle when a request is pending (bit 7 of panelState), then runs the current action.
void win_open(Entity *e) {
    if (effectState.panelState & 0x80) {
        e->action = 1;
    }
    win_open_actions[e->action](e);
}

// First action: sets panelState to 0xc3 (a request for slot 3, no panel) and goes on to open_move.
void open_init(Entity *e) {
    e->action = 2;
    effectState.panelState = 0xc3;
}

// open_idle, 0x0205c08c: waits for the panel request (bit 7 of the panel state), takes the slot from its low bits and
// either closes the panel layers (slot 3) or sets up the window register values of the slot and starts opening.
void open_idle(Entity *e) {
    static u16 win_open_table[] = {0x2020, 0x4040, 0x6060}; // window height by slot
    u8 state = effectState.panelState;
    u8 slot;
    u16 windowRows;
    u8 height;
    if (!(state & 0x80)) {
        return;
    }
    slot = state & 3;
    e->type2 = slot;
    effectState.panelState = slot | 0x40;
    effectState.panelShown = 1;
    if (slot >= 3) {
        displayState.displayFlags &= 0xf9ff;
        return;
    }
    displayState.displayFlags |= 0x2600;
    displayState.winIn = 0x3f;
    displayState.winOut = 0x1f39;
    displayState.win0H = 0xf0;
    windowRows = win_open_table[slot];
    displayState.win0V = windowRows;
    height = windowRows;
    displayState.bg[2].scrollY = -height;
    displayState.bg[1].scrollY = displayState.bg[2].scrollY;
    e->timer = height;
    e->subtimer = 0;
    e->action++;
    SoundReq(0x43);
}

// Grows window 0 downward by 4 lines a frame up to 0x28 to unroll the panel, then turns the window off, clears the
// request and waits again.
void open_move(Entity *e) {
    effectState.panelShown = 1;
    if (e->subtimer < 0x28) {
        e->subtimer += 4;
        displayState.win0V = (e->timer << 8) | (e->timer + e->subtimer);
    } else {
        displayState.displayFlags &= 0xdfff;
        effectState.panelState = e->type2;
        e->action = 1;
    }
}

// Mini panel: runs the handler of the current action.
void panel_copy(Entity *e) {
    panel_copy_actions[e->action](e);
}

// Sets the mini panel up.
void copy_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 3;
}

// copy_appear, 0x0205c204: the copy panel slides in. First frame: picks the animation row for the panel phase and
// starts the move from the current x; later frames follow the move line and hand over to action 2 at the end.
void copy_appear(Entity *e) {
    Vars_Option *v = VARS(Vars_Option, e);
    effectState.panelShown = 1;
    if (e->subAction == 0) {
        u8 row;
        e->subAction++;
        e->subtimer = effectState.panelPhase;
        // the phase is read again after the subtimer store (volatile read keeps the second load)
        switch (*(volatile u8 *)&effectState.panelPhase) {
        case 0:
            row = 0;
            break;
        case 2:
            row = 1;
            break;
        case 3:
            row = 3;
            break;
        default:
            row = 2;
            break;
        }
        v->animBounds[1] = option_copyAppearTable[row][e->type2 * 2];
        v->patBase = option_copyAppearTable[row][e->type2 * 2 + 1];
        v->animBounds[0] = e->x.HALF.HI;
        ObjAnimMoveSet(e, v->animBounds, 0x14);
    } else if (ObjAnimMoveLine(e) != 0) {
        e->action = 2;
        e->subAction = 0;
    }
    miniPanelPatSet(e);
}

// Stays in place until panelPhase changes, then starts to slide down out of the screen.
void copy_move(Entity *e) {
    Vars_Option *vars = VARS(Vars_Option, e);

    miniPanelPatSet(e);
    if (e->subtimer == effectState.panelPhase) {
        return;
    }
    vars->animBounds[0] = e->x.HALF.HI;
    vars->animBounds[1] = 0xc0;
    ObjAnimMoveSet(e, vars->animBounds, 0x14);
    e->action = 3;
    effectState.panelShown = 1;
}

// Follows the move out; at its end goes back to copy_appear and sets hideDone.
void copy_hide(Entity *e) {
    effectState.panelShown = 1;
    miniPanelPatSet(e);
    if (ObjAnimMoveLine(e)) {
        e->action = 1;
        effectState.hideDone = 1;
    }
}

// Picks the picture of the mini panel: the highlighted one, with the star beside it, when slotB is 3 and the cursor is
// on type2.
void miniPanelPatSet(Entity *e) {
    Vars_Option *vars = VARS(Vars_Option, e);

    if (effectState.slotB == 3 && e->type2 == effectState.cursorType) {
        star_adjust(e, -33, -10);
        vars->patSelect = 0;
    } else {
        vars->patSelect = 1;
    }
    e->frameIndex = vars->patBase + vars->patSelect;
}

// Background of the option screen: runs the handler of the current action.
void panel_mode(Entity *e) {
    panel_mode_actions[e->action](e);
}

// Starts with no phase shown (type2 0xff).
void mode_init(Entity *e) {
    e->action = 1;
    e->type2 = 0xff;
    e->timer = 0x20;
}

// Waits for panelPhase to change, then starts the background change.
void mode_wait(Entity *e) {
    if (e->type2 != effectState.panelPhase) {
        e->type2 = effectState.panelPhase;
        e->action = 2;
        effectState.panelShown = 1;
    }
}

// Scrolls BG0 away by 2 pixels a frame up to 0x20, then loads the screen data of the new phase.
void mode_out(Entity *e) {
    if (displayState.bg[0].scrollY < 0x20) {
        displayState.bg[0].scrollY += 2;
    } else {
        void *instance = KnifeApp_getInstance();
        u8 *resource = KnifeApp_getZeldaResource_08ddcc(instance, option_resourceIds[effectState.panelPhase]);
        MI_UncompressLZ16(resource, (void *)0x0600e000);
        e->action = 3;
    }
    effectState.panelShown = 1;
}

// Scrolls BG0 back to 0, then waits for the next change.
void mode_in(Entity *e) {
    if (displayState.bg[0].scrollY != 0) {
        displayState.bg[0].scrollY -= 2;
    } else {
        displayState.bg[0].scrollY = 0;
        e->action = 1;
    }
    effectState.panelShown = 1;
}

// moji_cursor, 0x0205c4c4: the letter-grid cursor sprite; on the first frame it shows itself, afterwards it follows
// the selected column (effectState.selection) and row (effectState.entryCount); rows from 5 on use a different bit.
void moji_cursor(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.oamPriority = 2;
        e->spriteSettings.drawList = 3;
        e->frameIndex = 0xe;
    }
    e->spriteSettings.draw = (effectState.entryCount >= 5) ? 0 : 2;
    e->x.HALF.HI = effectState.selection * 16 + 0x18;
    e->y.HALF.HI = effectState.entryCount * 16 + 0x35;
}

// Label under the letter grid for switching the letters, set up by language (one entry less outside Japanese);
// highlighted while the cursor is on it in row 5.
void change_panel(Entity *e) {
    u8 layer;

    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 2;
        if (languageIndex == 0) {
            e->frameIndex = 9;
            e->tileLo = e->type2 << 3;
        } else {
            if (e->type2 == 4) {
                PutObjWork(e);
                return;
            }
            e->frameIndex = 10;
            e->x.HALF.HI += e->type2 * 13;
            e->tileLo = e->type2 * 10;
        }
    }
    if (effectState.entryCount == 5 && effectState.cursorType == e->type2) {
        layer = 5;
    } else {
        layer = 6;
    }
    e->spriteSettings.palette = layer;
}

// Cursor over the name being entered: x from effectState.entryIndex, bobbing with entry_z_table.
void entry_cursor(Entity *e) {
    u8 offset;
    int x;

    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 2;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.drawList = 0;
        InitAnimationForceUpdate(e, 1);
    }
    if (effectState.entryIndex >= 6) {
        x = 0x4c;
    } else {
        x = (effectState.entryIndex << 3) + 0x24;
    }
    e->y.HALF.HI = 0xd;
    e->x.HALF.HI = x;
    offset = frameState.frameCount >> 2 & 7;
    e->z.HALF.HI = entry_z_table[offset];
    UpdateAnimationSingleFrame(e);
}

// The star cursor: registers itself in effectState.star, which star_adjust moves, and animates.
void star_cursor(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.drawList = 2;
        e->spriteSettings.oamPriority = 2;
        InitAnimationForceUpdate(e, 2);
        effectState.star = e;
    }
    UpdateAnimationSingleFrame(e);
}

// One of the two stars beside the language list (type2 0 left, 1 right), on the line of the selected language.
void langStar(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 2;
        e->x.HALF.HI = e->type2 * 0xb0 + 0x20;
        InitAnimationForceUpdate(e, 2);
    }
    e->y.HALF.HI = (languageIndex - 1) * 0x1c - 2;
    UpdateAnimationSingleFrame(e);
}

// Puts the star of effectState.star at offset (a, b) from e and shows it.
void star_adjust(Entity *e, s16 a, s16 b) {
    Entity *star = effectState.star;

    if (star == NULL) {
        return;
    }
    star->x.HALF.HI = e->x.HALF.HI + a;
    star->y.HALF.HI = e->y.HALF.HI + b;
    star->spriteSettings.draw = 2;
}

// langCursor, 0x0205c7b0: the language selection cursor. On the first frame it places itself on the line of its type2;
// afterwards it uses palette 2 while its line is the selected one (languageIndex) and palette 1 otherwise.
void langCursor(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~0xc00) | 0x400;
        e->spriteSettings.drawList = 2;
        e->spriteSettings.oamPriority = 2;
        e->spriteSettings.draw = 2;
        e->x.HALF.HI = 0x78;
        e->y.HALF.HI = (e->type2 - 1) * 0x1c - 2;
        e->frameIndex = 0xb;
    }
    e->spriteSettings.palette = (e->type2 == languageIndex) ? 2 : 1;
}

// Dialog box of the panel, one of three parts by type2: slides in at slot slotB, waits while panelMode is 2, then
// slides out and is removed. (effectState is read directly, not through a pointer, for the match.)
void option_dialog(Entity *e) {
    switch (e->type2) {
    case 1:
        e->frameIndex = effectState.unk_26 + 0x1e;
        e->drawFlags.sortPriority = 2;
        break;
    case 2:
        e->frameIndex = effectState.removeFlag + 0x21;
        e->drawFlags.sortPriority = 2;
        break;
    default:
        e->frameIndex = effectState.unk_25 + 0x1c;
        e->drawFlags.sortPriority = 1;
        break;
    }
    effectState.panelShown = 1;

    switch (e->action) {
    case 0:
        e->action = 1;
        e->spriteSettings.oamPriority = 1;
        e->spriteSettings.draw = 2;
        e->spriteSettings.drawList = 2;
        e->x.HALF.HI = option_dialogStartPositions[effectState.slotB][0];
        e->y.HALF.HI = option_dialogStartPositions[effectState.slotB][1];
        ObjAnimMoveSet(e, option_dialogPositions[effectState.slotB], 0x10);
        // falls through: the first frame already advances the move
    case 1:
        if (ObjAnimMoveLine(e)) {
            e->action = 2;
            effectState.panelShown = 0;
        }
        break;
    case 2:
        if (effectState.panelMode == 2) {
            return;
        }
        e->action = 3;
        ObjAnimMoveSet(e, option_dialogStartPositions[effectState.slotB], 10);
        SoundReq(0x44);
        break;
    default:
        if (ObjAnimMoveLine(e)) {
            PutObjWork(e);
        }
        break;
    }
}

// Empty action.
void option_nop(Entity *e) {
}

// Guide sprites: type2 nonzero follows the panel slot and shows when panelMode is 2; type2 0 marks a used save slot
// while the first phase is shown.
void optionGuide(Entity *e) {
    u8 slot;

    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.oamPriority = 1;
        if (e->type2 != 0) {
            e->spriteSettings.palette = 8;
            e->tileLo = 0xe0;
            InitAnimationForceUpdate(e, 0);
        } else {
            e->spriteSettings.drawList = 3;
            InitAnimationForceUpdate(e, 3);
        }
    }
    UpdateAnimationSingleFrame(e);
    e->spriteSettings.draw = 0;

    if (e->type2 != 0) {
        slot = effectState.panelState;
        e->y.HALF.HI = option_dialogPositions[slot][1] + 0x10;
        if (effectState.panelMode == 2) {
            e->spriteSettings.draw = 2;
        }
        return;
    }
    if (effectState.panelPhase != 0 || effectState.panelMode != 0) {
        return;
    }
    slot = effectState.panelState;
    if (slot >= 3) {
        return;
    }
    if (saveSlots[slot].status <= 0) {
        return;
    }
    e->y.HALF.HI = option_guideY[slot];
    e->spriteSettings.draw = 2;
}
