// nameEntryUIView: the name entry screen of a new save file (keyboard texts, cursor, character conversion, the state
// machine and the screen drawing).

#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/baseduiview.h"
#include "ui/shared_menu_state.h"
#include "knife/message/text_tokenizer.h"
#include "ui/view_construction.h"
#include "ui/fileselui.h"
#include "ui/nameentryui.h"
#include "ui/setuptext.h"
#include "ui/widget/uiobject.h"
#include "knife/app/knife_app.h"
#include "knife/subtask/subtask.h"
#include "sdk/os/dc_cache.h"
#include "ui/nameentry_align.h"
#include "knife/message/text_box_api.h"
#include "knife/message/rendertarget.h"
#include "ui/modeselui.h"
#include "ui/view_motion.h"
#include "game/keyread.h"
#include "sdk/fx/fx.h"
#include "ui/nameentryui_checkspace.h"
#include "engine/multisio_save.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/file_selection_buffers.h"
#include "game/bg_info.h"
#include "ui/groupselectuiview.h"
#include "sdk/mi/mi_memory.h"

extern "C" const void *nameEntryUIView_getCharTable(s32 unused, s32 flag);
extern const u8 nameEntryUpperCharTable[];
extern const u8 nameEntryLowerCharTable[];

// nameEntryUIView_getCharTable (0x020ae540): returns nameEntryLowerCharTable when flag is set, nameEntryUpperCharTable otherwise
const void *nameEntryUIView_getCharTable(s32 unused, s32 flag) {
    const void *table;

    table = nameEntryUpperCharTable;
    if (flag != 0) {
        table = nameEntryLowerCharTable;
    }
    return table;
}

extern "C" {
u32 Knife_Message_getCESObject_021770b4(const void *a);
}

extern "C" s32 nameEntryUIView_getText(void *self, Knife::Message::Text *out, u32 index, s32 language);
extern "C" void nameEntryUIView_initialize(nameEntryUIView *self);

// nameEntryUIView::getText (0x020ae558): ids 0x2328 to 0x232d are the name characters of the view, other ids come from the
// table of the character set
s32 nameEntryUIView_getText(void *selfv, Knife::Message::Text *out, u32 index, s32 language) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 slot;
    u32 handle;
    const u16 *str;
    const u16 *table;

    slot = (s32)index - 0x2328;
    if (slot >= 0 && slot < 6) {
        handle = Knife_Message_getCESObject_021770b4(self);
        str = &self->name[slot];
    } else {
        table = (const u16 *)nameEntryUIView_getCharTable((s32)self, self->charSet);
        handle = Knife_Message_getCESObject_021770b4(table);
        str = table + (slot - 6);
    }
    out->ces = (Knife::Message::ICharacterEncodingScheme *)handle;
    out->data = str;
    out->size = 2;
    return 1;
}

// nameEntryUIView::initialize (0x020ae5bc): initialises the base view, the flags and the 0x47 name entries
void nameEntryUIView_initialize(nameEntryUIView *self) {
    u32 off;
    u32 i;
    u8 *el;
    u32 value;
    UIViewTextTarget *item;

    basedUIView_initialize((basedUIView *)self);
    self->viewId = 5;
    self->exitState = 0;
    self->selIndex = 0;
    self->charSet = 0;
    self->group = 0;
    el = (u8 *)fileSelCtrl.bgCharBuffer;
    off = 0;
    for (i = 0; i < 0x47; i++) {
        value = off + 0x240;
        item = &nameEntryTextTargets[i];
        item->cellIndex = value;
        item->height = 2;
        item->unk_1c = 2;
        item->cellBase = el + (value << 5);
        off += 4;
    }
}

#define CTRL (&fileSelCtrl)

// Stops the move of o and places it at p (whole pixels)
static inline void SetPos(UIObject *o, const UIPos2 &p) {
    o->durationFP = 0;
    o->pos.x = p.x << 12;
    o->pos.y = p.y << 12;
}

// nameEntryUIView::viewWillApper (0x020ae634): clears the input state, sets up the text renderer and puts the
// selection cursor on the selected entry
void nameEntryUIView_viewWillApper(nameEntryUIView *self) {
    s32 language;

    self->exitState = 0;
    self->nameLength = 0;
    self->selIndex = 0;
    self->group = 0;
    self->cursorMove = 0;
    self->blinkTimer = 0;
    self->redrawTimer = 0;
    MI_CpuFill8(self->name, 0, sizeof(self->name));
    language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    MIi_CpuClearFast(0, fileSelCtrl.bgCharBuffer, 0x8000);
    nameEntryTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&nameEntryTextSceneInfo, (Knife::Message::Language)language, (Knife::Message::IExTextGetter *)(KnifeTextProvider *)self);
    UIPos2 p = nameEntryUIView_getPosFromSelIndex(self);
    SetPos(&CTRL->uiObjects[25], p);
    CTRL->uiObjects[25].priority = 2;
    CTRL->uiObjects[37].priority = 2;
    *(volatile u32 *)0x4001000 = (*(volatile u32 *)0x4001000 & ~0x1f00) | 0x1900;
}

// Draws the keyboard: centres the text of the character entries, redraws all 0x47 texts and sends the screen.
void nameEntryUIView_keybord_disp(void *self) {
    u32 i;

    for (i = 6; i < 0x47; i++) {
        nameEntryUIView_alignCenter(self, i, 0xe);
    }
    for (i = 0; i < 0x47; i++) {
        Knife_Message_RedrawText(i, 0);
    }

    FileSelectionTilemap *&bg1 = fileSelBuffers.bg1;
    DC_FlushRange(bg1, sizeof(FileSelectionTilemap));
    subTaskSendScr(1, bg1, 0, sizeof(FileSelectionTilemap));
}

// nameEntryUIView::alignCenter(index, width) (0x020ae7a8): centres the render target of the entry index horizontally in
// width, using the first two bytes of the text range entry found for the entry's text id (the first is the left offset
// and the second the width)
void nameEntryUIView_alignCenter(void *self, s32 index, s32 width) {
    u16 textId;
    Knife::Message::RenderTarget *target;
    NNSG2dFont *font;
    u32 range;
    NNSG2dGlyphWidth *entry;
    s16 savedY;

    textId = nameEntryUIView_getTextFromIndex(self, index);
    target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(index);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    range = NNS_G2dFontFindGlyphIndex(font, textId);
    if (range == 0xffff) {
        range = font->data->defaultGlyph;
    }
    entry = NNS_G2dFontGetCharWidthsFromIndex(font, range);
    savedY = target->textStartY;
    target->textStartX = -entry->bearing + (width - entry->width) / 2;
    target->textStartY = savedY;
}

// nameEntryUIView_cleanupText (0x020ae824): jumps to the cleanup of the text renderer
void nameEntryUIView_cleanupText(void) {
    Knife_Message_CleanupTextRenderer();
}

extern u8 nameEntryTabPosY[];

extern "C" {
u16 nameEntryUIView_getTextFromIndex(void *self, s32 index);
}

// nameEntryUIView::getPosFromSelIndex (0x020ae830): position of the selected entry: the tab of the group when one is set,
// otherwise the entry at selIndex
UIPos2 nameEntryUIView_getPosFromSelIndex(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 sel;
    s32 idx;
    UIPos2 pos;

    sel = self->group;
    if (sel != 0) {
        idx = sel - 1;
        pos.x = nameEntryTabPos[idx].x + 0x14;
        pos.y = *(s32 *)(nameEntryTabPosY + idx * 8) + 8;
    } else {
        idx = self->selIndex + 6;
        pos.x = nameEntryTextTargets[idx].column * 8 + 6;
        pos.y = nameEntryTextTargets[idx].row * 8 + 6;
    }
    return pos;
}

// nameEntryUIView::getPosFromNameIndex (0x020ae8c0): screen position of the name entry after the last character
UIPos2 nameEntryUIView_getPosFromNameIndex(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    UIViewTextTarget *item;
    UIPos2 pos;

    item = &nameEntryTextTargets[self->nameLength];
    pos.x = item->column * 8 + 8;
    pos.y = item->row * 8 + 8;
    return pos;
}

// nameEntryUIView::getTextFromIndex (0x020ae908): the character of the entry; the first six are in the view, the others
// come from the table of the language flag
u16 nameEntryUIView_getTextFromIndex(void *selfv, s32 index) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 id;
    const void *table;

    id = nameEntryTextTargets[index].msgId - 0x2328;
    if (index < 6) {
        return self->name[index];
    }
    table = nameEntryUIView_getCharTable((s32)self, self->charSet);
    return *(u16 *)((u8 *)table + (id - 6) * 2);
}

// nameEntryUIView_getSelectedText (0x020ae954): the character at the cursor (the first six entries are the name)
u16 nameEntryUIView_getSelectedText(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    return nameEntryUIView_getTextFromIndex(self, self->selIndex + 6);
}

// nameEntryUIView::moveOut (0x020ae968): slides the two title objects, the list and the panel off the screen
void nameEntryUIView_moveOut(void *self) {
    UIObject_movePos(&fileSelTitleObjectA, (fileSelTitlePos.x - 0x100) << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelTitleObjectB, (fileSelTitlePos.x - 0x100) << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&nameEntryListPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] - 0x20) << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
}

#define NAME_CTRL (&fileSelCtrl)

// nameEntryUIView_updateCursor (0x020aea40): the key handling of the name entry screen. Moves the cursor over the
// character grid (5 rows by 13 columns) and the buttons of the bottom row, handles A, B, SELECT, L and R, then moves
// the cursor objects to the selected entry and blinks the name cursor.
void nameEntryUIView_updateCursor(void *selfPtr) {
    nameEntryUIView *self = (nameEntryUIView *)selfPtr;
    s8 prevGroup;
    s8 oldRow;
    s8 oldColumn;
    UIPos2 target;
    UIPos2 from;
    s32 duration;

    self->row = self->selIndex % 5;
    self->column = self->selIndex / 5;
    prevGroup = self->group;
    KeyRepeat();
    oldRow = self->row;
    oldColumn = self->column;
    if (self->cursorMove == 0) {
        switch (keysPressed) {
        case 8:
            nameEntryUIView_setRowCursor(self);
            break;
        case 2:
            if (self->nameLength == 0) {
                nameEntryUIView_moveOut(self);
                self->exitState = 3;
                fileSelCtrl.selectedSlot = 0;
                SoundReq(0x44);
                return;
            }
            nameEntryUIView_backspace(self);
            self->redrawTimer = 8;
            nameEntryUIView_updateScreen(self, 1);
            break;
        case 1:
            nameEntryUIView_pushAKey(self);
            break;
        case 0x200:
            self->charSet--;
            if (self->charSet < 0) {
                self->charSet = 1;
            }
            if (self->group >= 1 && self->group <= 2) {
                self->group--;
                if (self->group == 0) {
                    self->group = 2;
                }
            }
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
            break;
        case 0x100:
            self->charSet++;
            if (self->charSet > 1) {
                self->charSet = 0;
            }
            if (self->group >= 1 && self->group <= 2) {
                self->group++;
                if (self->group > 2) {
                    self->group = 1;
                }
            }
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
            break;
        case 0x40:
            if (self->group != 0) {
                nameEntryUIView_clampGroup(self, &self->column);
                self->group = 0;
                SoundReq(0x3d);
            } else {
                self->row = oldRow - 1;
            }
            break;
        case 0x80:
            if (self->group != 0) {
                nameEntryUIView_clampGroup(self, &self->column);
            } else {
                self->row = oldRow + 1;
            }
            break;
        case 0x10:
            if (self->group != 0) {
                self->group++;
                if (self->group >= 5) {
                    self->group = 4;
                } else {
                    SoundReq(0x3d);
                }
            } else {
                self->column = oldColumn + 1;
            }
            break;
        case 0x20:
            if (self->group != 0) {
                self->group--;
                if (self->group == 0) {
                    self->group = 1;
                } else {
                    SoundReq(0x3d);
                }
            } else {
                self->column = oldColumn - 1;
            }
            break;
        }
        if (self->group == 0) {
            if (self->column > 0xc) {
                self->column = 0xc;
            }
            if (self->column < 0) {
                self->column = 0;
            }
            if (self->row > 5) {
                self->row = 5;
            }
            if (self->row < 0) {
                self->row = 0;
            }
            if (oldRow != self->row) {
                SoundReq(0x3d);
            }
            if (oldColumn != self->column) {
                SoundReq(0x3d);
            }
            self->group = nameEntryUIView_getCursorGroup(self, self->row, self->column);
            if (self->group != 0) {
                self->row = 4;
            }
        }
        if (UIObject_getDurationRatio(&fileSelListPanel) == 0x1000) {
            if (self->nameLength == 0) {
                UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames,
                                 ANIMATION_CURVE_EASE_OUT);
            } else {
                UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12,
                                 (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
            }
        }
    }
    nameEntryUIView_changeCharSet(self);
    self->selIndex = self->column * 5 + self->row;
    // the casts on target and from keep both positions in memory, as in the original
    *(UIPos2 *)&target = nameEntryUIView_getPosFromSelIndex(self);
    if (self->redrawTimer > 0) {
        self->redrawTimer--;
        if (self->redrawTimer == 0) {
            nameEntryUIView_updateScreen(self, 1);
        }
    }
    if (self->cursorMove == 2 && UIObject_getDurationRatio(&fileSelUIObjects[25]) == 0x1000) {
        self->cursorMove = 0;
        nameEntryUIView_updateScreen(self, 1);
    }
    if (self->cursorMove != 2) {
        if (self->cursorMove != 0) {
            *(UIPos2 *)&from = NAME_CTRL->uiObjects[25].pos;
            s32 ty = target.y;
            s32 dist = FX_Sqrt(((from.x >> 12) - target.x) * ((from.x >> 12) - target.x) +
                               ((from.y >> 12) - ty) * ((from.y >> 12) - ty));
            s32 py = ty << 12;
            s32 px = target.x << 12;
            duration = dist / 768;
            UIObject_movePos(&fileSelUIObjects[25], px, py, duration, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(&fileSelUIObjects[38], px, py, duration, ANIMATION_CURVE_EASE_OUT);
            self->cursorMove = 2;
        } else {
            NAME_CTRL->uiObjects[25].durationFP = 0;
            NAME_CTRL->uiObjects[25].pos.x = target.x << 12;
            NAME_CTRL->uiObjects[25].pos.y = target.y << 12;
            NAME_CTRL->uiObjects[38].durationFP = 0;
            NAME_CTRL->uiObjects[38].pos.x = target.x << 12;
            NAME_CTRL->uiObjects[38].pos.y = target.y << 12;
        }
    }
    if (prevGroup != self->group && UIObject_getDurationRatio(&fileSelUIObjects[25]) == 0x1000) {
        nameEntryUIView_updateScreen(self, 1);
    }
    if (self->group != 0) {
        if (self->cursorMove == 2) {
            fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x19);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x26);
        }
    } else {
        fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x19);
    }
    if (self->nameLength == 6) {
        return;
    }
    target = nameEntryUIView_getPosFromNameIndex(self);
    NAME_CTRL->uiObjects[37].durationFP = 0;
    NAME_CTRL->uiObjects[37].pos.x = target.x << 12;
    NAME_CTRL->uiObjects[37].pos.y = target.y << 12;
    if (self->blinkTimer < 0x1e) {
        fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x25);
    }
    if (++self->blinkTimer > 0x3c) {
        self->blinkTimer = 0;
    }
}

// nameEntryUIView_getCursorGroup (0x020af050): maps the index r2 of the entry to a group 1 to 4 when the mode is 5,
// otherwise returns the group
s32 nameEntryUIView_getCursorGroup(void *selfv, s32 mode, s32 index) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    if (mode == 5) {
        if (index >= 0 && index <= 2) {
            return 1;
        }
        if (index >= 3 && index <= 6) {
            return 2;
        }
        if (index >= 7 && index <= 9) {
            return 3;
        }
        if (index >= 10 && index <= 12) {
            return 4;
        }
    }
    return self->group;
}

// Moves the cursor to the final column of the current row.
void nameEntryUIView_setRowCursor(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 position;
    s32 row;

    if (self->group == 4) {
        return;
    }
    position = self->selIndex;
    row = position / 5;
    self->column = row;
    *(volatile s8 *)&self->row = 4;
    self->selIndex = (s16)(self->column * 5 + 4);
    self->cursorMove = 1;
    *(volatile s8 *)&self->group = 4;
}

extern "C" {
void nameEntryUIView_keybord_disp(void *self);
}

// nameEntryUIView::backspace (0x020af104): removes the last character of the name and redraws the entries
void nameEntryUIView_backspace(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u32 i;

    if (self->nameLength == 0) {
        return;
    }
    self->nameLength = self->nameLength - 1;
    if (self->nameLength < 0) {
        self->nameLength = 0;
    }
    self->name[self->nameLength] = 0;
    i = 0;
    while (i < (u32)(self->nameLength + 1)) {
        Knife_Message_RedrawText(i, 0);
        i++;
    }
    SoundReq(0x94);
}

// nameEntryUIView_changeCharSet (0x020af17c): switches the character table of the keyboard (mode 1 or 2) and reloads it
void nameEntryUIView_changeCharSet(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 mode;

    mode = self->group;
    switch (mode) {
    case 1:
        if (self->charSet != 0) {
            self->charSet = 0;
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
        }
        break;
    case 2:
        if (self->charSet != 1) {
            self->charSet = 1;
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
        }
        break;
    }
}

// nameEntryUIView::pushAKey (0x020af1f4): enters the selected character, deletes one, or confirms the name
void nameEntryUIView_pushAKey(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u16 ch;
    u32 i;

    switch (self->group) {
    case 0:
        ch = nameEntryUIView_jpMojiCheck(self, nameEntryUIView_getSelectedText(self));
        if (ch == 0) {
            SoundReq(0x40);
            return;
        }
        s32 count = self->nameLength;
        self->nameLength = count + 1;
        self->name[count] = ch;
        if (self->nameLength >= 6) {
            self->nameLength = 6;
            nameEntryUIView_setRowCursor(self);
        }
        for (i = 0; i < self->nameLength; i++) {
            nameEntryUIView_alignCenter(self, i, 0xf);
            Knife_Message_RedrawText(i, 0);
        }
        SoundReq(0x93);
        break;
    case 3:
        nameEntryUIView_backspace(self);
        break;
    case 4:
        if (self->nameLength > 0 && nameEntryUIView_checkSpace(self)) {
            UIObject_movePos(&nameEntryListPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] - 0x20) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
            self->exitState = 4;
            return;
        }
        {
            s32 num = self->nameLength;
            if (num == 6) {
                self->nameLength = num - 1;
            }
        }
        SoundReq(0x40);
        break;
    }
}

// nameEntryUIView::checkSpace() const (0x020af344): returns 1 when any of the entered characters (the count
// is a signed byte) is not a space (0x20). The count is read again every pass (volatile access).
s32 nameEntryUIView_checkSpace(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u32 i;

    for (i = 0; i < (u32) * (volatile s8 *)&self->nameLength; i++) {
        if (self->name[i] != 0x20) {
            return 1;
        }
    }
    return 0;
}

// nameEntryUIView_clampGroup (0x020af380): when the group is 1 to 4, moves the value at *group into the
// range of that group (0 to 2, 3 to 6, 7 to 9, 10 to 12) by setting it to the first value of the range if it is outside
void nameEntryUIView_clampGroup(void *selfv, s8 *group) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    switch (self->group) {
    case 1:
        if (*group < 0 || *group > 2) {
            *group = 0;
        }
        break;
    case 2:
        if (*group < 3 || *group > 6) {
            *group = 3;
        }
        break;
    case 3:
        if (*group < 7 || *group > 9) {
            *group = 7;
        }
        break;
    case 4:
        if (*group < 10 || *group > 12) {
            *group = 10;
        }
        break;
    }
}

extern "C" {
void fsCreateFile(s32 a);
void subtask_dialogDelete(void);
extern "C" void clearSaveData(s32 a);
}

// Copies the entered name to the selected save slot and starts the registration delay.
void nameEntryUIView_entryCheck(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u32 i;
    MultiSioEntry *slot;
    u8 selectedSlot;

    i = 0;
    selectedSlot = fileSelCtrl.selectedSlot;
    if ((u32)self->nameLength <= i) {
        goto copyDone;
    }
    {
        slot = &saveSlots[selectedSlot];
        do {
            slot->str08[i] = self->name[i];
            i++;
        } while (i < (u32)*(volatile s8 *)&self->nameLength);
    }
copyDone:
    subtask_dialogCreate(8, 0, 0, 0);
    self->exitState = 5;
    self->registerTimer = 0x1e;
}

// nameEntryUIView::entry_regist (0x020af4a0): counts down the registration timer; at zero it clears the
// selected slot when it holds a name (state 6) or leaves the screen (state 7)
void nameEntryUIView_entry_regist(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u8 sel;
    u8 timer;

    sel = fileSelCtrl.selectedSlot;
    if (self->registerTimer == 0xf) {
        fsCreateFile(sel);
    }
    timer = self->registerTimer;
    self->registerTimer = timer - 1;
    if (timer != 0) {
        return;
    }
    subtask_dialogDelete();
    if (saveSlots[sel].status != 0) {
        clearSaveData(sel);
        subtask_dialogCreate(6, 0, 0, 0);
        self->exitState = 6;
        self->messageTimer = 0x78;
    } else {
        self->exitState = 7;
        nameEntryUIView_moveOut(self);
        SoundReq(0x44);
    }
}

extern "C" {
void nameEntryUIView_update(void *self);
}

// nameEntryUIView::update (0x020af548): runs the state of the name entry screen: 0 load, 1 slide in,
// 2 keyboard, 3 slide out, 4 check, 5 register, 6 wait, 7 slide out and pop; then draws the list objects and sends the
// text cells
void nameEntryUIView_update(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u8 **cellBufferRef;

    switch (self->exitState) {
    case 0:
        nameEntryUIView_loadScreen(self);
        nameEntryUIView_keybord_disp(self);
        knife_title_dialogDisp(0x839);
        self->exitState = 1;
        break;
    case 1:
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[1].durationFP = 0;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[1].pos.x = (fileSelTitlePos.x - 0x100) << 12;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[1].pos.y = fileSelTitlePos.y << 12;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[2].durationFP = 0;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[2].pos.x = (fileSelTitlePos.x - 0x100) << 12;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[2].pos.y = fileSelTitlePos.y << 12;
        UIObject_movePos(&fileSelTitleObjectA, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelTitleObjectB, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        fileSelCtrl.uiObjects[24].durationFP = 0;
        fileSelCtrl.uiObjects[24].pos.x = sTopPanelPos[0] << 12;
        fileSelCtrl.uiObjects[24].pos.y = (sTopPanelPos[1] - 0x20) << 12;
        UIObject_movePos(&nameEntryListPanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        fileSelCtrl.uiObjects[23].durationFP = 0;
        fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
        fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        self->exitState = 2;
        break;
    case 2:
        *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&fileSelTitleObjectB) == 0x1000) {
            nameEntryUIView_updateCursor(self);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&nameEntryListPanel) == 0x1000) {
            basedUIView_pop_view(&fileSelCtrl.base);
            return;
        }
        break;
    case 4:
        nameEntryUIView_entryCheck(self);
        break;
    case 5:
        nameEntryUIView_entry_regist(self);
        break;
    case 6:
        if (self->messageTimer == 0) {
            if (keysPressed & 1) {
                subtask_dialogDelete();
                self->exitState = 2;
            }
        } else {
            self->messageTimer--;
        }
        break;
    case 7:
        if (UIObject_getDurationRatio(&nameEntryListPanel) == 0x1000) {
            fileSelCtrl.selectedSlot = 0;
            basedUIView_pop_view(&fileSelCtrl.base);
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, 0x18);
    fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, 0x17);
    cellBufferRef = &fileSelBuffers.cells;
    DC_FlushRange(*cellBufferRef + 0x4800, 0x2800);
    subTaskSendBgChar(1, *cellBufferRef + 0x4800, 0x4800, 0x2800);
}

// nameEntryUIView::updateScreen (0x020af7ec): sets the palette of the four keyboard tabs (selected tab, current
// keyboard, shift lit) and, when mode is not 0, sends the changed rows of the screen
void nameEntryUIView_updateScreen(void *selfv, s32 mode) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u16 on = 1;
    BGInfo *info = &nameEntryBgInfo;
    s32 height = 2;
    u16 on2 = on;
    u16 off = height;
    u32 i;

    for (i = 0; i < 4; i++) {
        u16 palette = off;
        if (self->group - 1 == i || self->charSet == i) {
            palette = on;
        }
        if (i == 2 && self->redrawTimer != 0) {
            palette = on2;
        }
        set_bg_pal_xywh((u8 *)info->scrChunk->rawData, nameEntryTabPos[i].x / 8, nameEntryTabPos[i].y / 8, 5, height, palette);
    }
    if (mode != 0) {
        u16 *buffer = (u16 *)info->scrChunk->rawData;
        subTaskSendScr(1, buffer + 0x240, 0x480, 0x80);
    }
}

// opt_propagation off keeps the three base pointers in the registers the ROM uses.
#pragma opt_propagation off

// nameEntryUIView::loadScreen (0x020af8c8): draws the title character of the selected keyboard, redraws the screen and
// sends the background and the character screen
void nameEntryUIView_loadScreen(void *self) {
    NameEntryLoadTable table = nameEntrySlotCharTable;
    BGInfo *info = &nameEntryBgInfo;

    set_bg_char_16_16((u8 *)info->scrChunk->rawData, 2, 2, 4, table.entry[fileSelCtrl.selectedSlot]);
    nameEntryUIView_updateScreen(self, 0);
    NNSG2dScreenData *scr = info->scrChunk;
    MIi_CpuCopyFast(scr->rawData, fileSelCtrl.bg1ScreenBuffer, scr->szByte);
    scr = fileSelCtrl.slotsA[2].info.scrChunk;
    subTaskSendScr(2, scr->rawData, 0, scr->szByte);
}
#pragma opt_propagation reset

extern "C" {
s32 nameEntryUIView_IsDakuonConvertable(void *self, u16 ch);
s32 nameEntryUIView_IsHandakuonConvertable(void *self, u16 ch);
u16 nameEntryUIView_DakuonConvert(void *self, u16 ch);
u16 nameEntryUIView_HandakuonConvert(void *self, u16 ch);
}

// nameEntryUIView::jpMojiCheck (0x020af978): when the character is the voiced (0x309b) or semi-voiced (0x309c) sound
// mark, combines it with the last character of the name; other characters are returned unchanged
u16 nameEntryUIView_jpMojiCheck(void *selfv, u16 ch) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u16 last;
    u16 result;

    if (ch != 0x309b && ch != 0x309c) {
        return ch;
    }
    if (self->nameLength == 0) {
        return 0;
    }
    last = self->name[self->nameLength - 1];
    if (ch == 0x309c) {
        if (nameEntryUIView_IsHandakuonConvertable(self, last) == 0) {
            return 0;
        }
        result = nameEntryUIView_HandakuonConvert(self, last);
    } else {
        if (nameEntryUIView_IsDakuonConvertable(self, last) == 0) {
            return 0;
        }
        result = nameEntryUIView_DakuonConvert(self, last);
    }
    self->nameLength = self->nameLength - 1;
    return result;
}

extern "C" {
s32 nameEntryUIView_IsDakuon(void *self, u16 ch);
s32 nameEntryUIView_IsHanDakuon(void *self, u16 ch);
}

extern const u16 nameEntryDakuonChars[];
extern const u16 nameEntryHanDakuonChars[];

// nameEntryUIView::IsDakuon (0x020afa1c): TRUE for the voiced kana 0x304c and for the characters in nameEntryDakuonChars
s32 nameEntryUIView_IsDakuon(void *self, u16 ch) {
    const u16 *p;
    u16 cur;

    p = nameEntryDakuonChars;
    cur = 0x304c;
    while (1) {
        if (cur == ch) {
            return 1;
        }
        cur = *(++p);
        if (cur == 0) {
            return 0;
        }
    }
}

// nameEntryUIView::IsHanDakuon (0x020afa4c): TRUE for the semi-voiced kana 0x3071 and for the characters in nameEntryHanDakuonChars
s32 nameEntryUIView_IsHanDakuon(void *self, u16 ch) {
    const u16 *p;
    u16 cur;

    p = nameEntryHanDakuonChars;
    cur = 0x3071;
    while (1) {
        if (cur == ch) {
            return 1;
        }
        cur = *(++p);
        if (cur == 0) {
            return 0;
        }
    }
}

extern "C" {
}

// nameEntryUIView::IsDakuonConvertable (0x020afa7c): TRUE for the kana that have a voiced form (ka to ho rows, the
// katakana equivalents, and 0x30a6 / 0x30f4)
s32 nameEntryUIView_IsDakuonConvertable(void *self, u16 ch) {
    if ((ch >= 0x304b && ch <= 0x3062) || (ch >= 0x30ab && ch <= 0x30c2) || (ch >= 0x3064 && ch <= 0x3069) ||
        (ch >= 0x30c4 && ch <= 0x30c9) || (ch >= 0x306f && ch <= 0x307d) || (ch >= 0x30cf && ch <= 0x30dd) ||
        ch == 0x30a6 || ch == 0x30f4) {
        return 1;
    }
    return 0;
}

// nameEntryUIView::IsHandakuonConvertable (0x020afb4c): TRUE for the kana of the ha row and the range 0x306f to 0x307d
s32 nameEntryUIView_IsHandakuonConvertable(void *self, u16 ch) {
    if ((ch >= 0x306f && ch <= 0x307d) || (ch >= 0x30cf && ch <= 0x30dd)) {
        return 1;
    }
    return 0;
}

// nameEntryUIView::DakuonConvert (0x020afb94): converts a kana to the voiced or the unvoiced form, by the dakuon tables
u16 nameEntryUIView_DakuonConvert(void *self, u16 ch) {
    if (nameEntryUIView_IsDakuon(self, ch) != 0) {
        if (ch == 0x30f4) {
            return 0x30f4 - 0x4e;
        }
        return ch - 1;
    }
    if (nameEntryUIView_IsHanDakuon(self, ch) != 0) {
        return ch - 1;
    }
    if (ch == 0x30a6) {
        return 0x30a6 + 0x4e;
    }
    return ch + 1;
}

// nameEntryUIView::HandakuonConvert (0x020afc0c): converts a kana to the semi-voiced or the unvoiced form
u16 nameEntryUIView_HandakuonConvert(void *self, u16 ch) {
    if (nameEntryUIView_IsDakuon(self, ch) != 0) {
        return ch + 1;
    }
    if (nameEntryUIView_IsHanDakuon(self, ch) != 0) {
        return ch - 2;
    }
    return ch + 2;
}

// nameEntryUIView_noop (0x020afc5c): an empty function (the entry of a virtual slot)
void nameEntryUIView_noop(void *self) {
}

// nameEntryUIView_getText_adjust (0x020afc60): this-adjusting thunk (this - 0x30) of getText for the secondary base.
// The compiler generates it for the virtual override; it is written as instructions because the vtable that would
// own it cannot be reproduced.
extern "C" asm s32 nameEntryUIView_getText_adjust(void *self, void *text, u32 textId, s32 language) {
    ldr ip, =-0x30
    add r0, r0, ip
    b nameEntryUIView_getText
}
