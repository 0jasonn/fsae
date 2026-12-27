#include "actor/object/option.h"
#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"
#include "sdk/mi/mi_uncompress.h"
#include "actor/object/moji.h"
#include "engine/effect_state.h"
#include "engine/irq.h"
#include "engine/multisio_save.h"

// Option panel screen (module option): the actors of the panel window, the mini panels, the background changes, the
// cursors and stars, the dialog boxes and the guides. Their shared state is in effectState.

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

extern const u16 option_dialogStartPositions[]; // (x, y) per slot
extern const u16 data_020d8a9a[]; // the y halfwords of option_dialogStartPositions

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
        e->x.HALF.HI = option_dialogStartPositions[effectState.slotB * 2];
        e->y.HALF.HI = data_020d8a9a[effectState.slotB * 2];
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
        ObjAnimMoveSet(e, &option_dialogStartPositions[effectState.slotB * 2], 10);
        SoundReq(0x44);
        break;
    default:
        if (ObjAnimMoveLine(e)) {
            PutObjWork(e);
        }
        break;
    }
}

// Per-slot dialog position {x, y} and animation bounds; the slot is effectState.slotB or effectState.panelState
extern const u8 option_guideY[];

// Empty action.
void option_nop(void) {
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
