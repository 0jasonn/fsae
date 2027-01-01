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

// The characters of the two keyboards, one column of the grid per line (the index of a key is column * 5 + row):
// capitals first, small letters second
static const u16 nameEntryUpperCharTable[66] = {
    'A', 'N', 0x00c0, 0x00cf, '0',
    'B', 'O', 0x00c1, 0x00d0, '1',
    'C', 'P', 0x00c2, 0x00d1, '2',
    'D', 'Q', 0x00c4, 0x00d2, '3',
    'E', 'R', 0x00c6, 0x00d3, '4',
    'F', 'S', 0x00c7, 0x00d4, '5',
    'G', 'T', 0x00c8, 0x00d6, '6',
    'H', 'U', 0x00c9, 0x0152, '7',
    'I', 'V', 0x00ca, 0x00d9, '8',
    'J', 'W', 0x00cb, 0x00da, '9',
    'K', 'X', 0x00cc, 0x00db, ',',
    'L', 'Y', 0x00cd, 0x00dc, '.',
    'M', 'Z', 0x00ce, '-', ' ',
    0,
};
static const u16 nameEntryLowerCharTable[66] = {
    'a', 'n', 0x00e0, 0x00ef, '0',
    'b', 'o', 0x00e1, 0x00f0, '1',
    'c', 'p', 0x00e2, 0x00f1, '2',
    'd', 'q', 0x00e4, 0x00f2, '3',
    'e', 'r', 0x00e6, 0x00f3, '4',
    'f', 's', 0x00e7, 0x00f4, '5',
    'g', 't', 0x00e8, 0x00f6, '6',
    'h', 'u', 0x00e9, 0x0153, '7',
    'i', 'v', 0x00ea, 0x00f9, '8',
    'j', 'w', 0x00eb, 0x00fa, '9',
    'k', 'x', 0x00ec, 0x00fb, ',',
    'l', 'y', 0x00ed, 0x00fc, '.',
    'm', 'z', 0x00ee, '-', ' ',
    0,
};

// The voiced kana (hiragana, then katakana), 0 at the end
static const u16 nameEntryDakuonChars[42] = {
    0x304c, 0x304e, 0x3050, 0x3052, 0x3054, 0x3056, 0x3058, 0x305a, 0x305c, 0x305e,
    0x3060, 0x3062, 0x3065, 0x3067, 0x3069, 0x3070, 0x3073, 0x3076, 0x3079, 0x307c,
    0x30ac, 0x30ae, 0x30b0, 0x30b2, 0x30b4, 0x30b6, 0x30b8, 0x30ba, 0x30bc, 0x30be,
    0x30c0, 0x30c2, 0x30c5, 0x30c7, 0x30c9, 0x30d0, 0x30d3, 0x30d6, 0x30d9, 0x30dc,
    0x30f4, 0,
};
// The semi-voiced kana, 0 at the end
static const u16 nameEntryHanDakuonChars[11] = {
    0x3071, 0x3074, 0x3077, 0x307a, 0x307d, 0x30d1, 0x30d4, 0x30d7, 0x30da, 0x30dd,
    0,
};

// Positions of the four buttons of the bottom row (the keyboard tabs)
static const UIPos2 nameEntryTabPos[4] = {{32, 144}, {80, 144}, {136, 144}, {184, 144}};

// The texts of the screen: the six characters of the name, then the 65 keys (13 columns of 5 rows)
static Knife::Message::RenderTargetDesc nameEntryTextTargets[0x47] = {
    {0x2328, 11, NULL, 0, 10, 4, 12, 2, 15, 2, 2, 0, 0, 0},
    {0x2329, 11, NULL, 0, 12, 4, 12, 2, 15, 2, 2, 0, 0, 0},
    {0x232a, 11, NULL, 0, 14, 4, 12, 2, 15, 2, 2, 0, 0, 0},
    {0x232b, 11, NULL, 0, 16, 4, 12, 2, 15, 2, 2, 0, 0, 0},
    {0x232c, 11, NULL, 0, 18, 4, 12, 2, 15, 2, 2, 0, 0, 0},
    {0x232d, 11, NULL, 0, 20, 4, 12, 2, 15, 2, 2, 0, 0, 0},
    {0x232e, 11, NULL, 0, 3, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x232f, 11, NULL, 0, 3, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2330, 11, NULL, 0, 3, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2331, 11, NULL, 0, 3, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2332, 11, NULL, 0, 3, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2333, 11, NULL, 0, 5, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2334, 11, NULL, 0, 5, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2335, 11, NULL, 0, 5, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2336, 11, NULL, 0, 5, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2337, 11, NULL, 0, 5, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2338, 11, NULL, 0, 7, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2339, 11, NULL, 0, 7, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x233a, 11, NULL, 0, 7, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x233b, 11, NULL, 0, 7, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x233c, 11, NULL, 0, 7, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x233d, 11, NULL, 0, 9, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x233e, 11, NULL, 0, 9, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x233f, 11, NULL, 0, 9, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2340, 11, NULL, 0, 9, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2341, 11, NULL, 0, 9, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2342, 11, NULL, 0, 11, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2343, 11, NULL, 0, 11, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2344, 11, NULL, 0, 11, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2345, 11, NULL, 0, 11, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2346, 11, NULL, 0, 11, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2347, 11, NULL, 0, 13, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2348, 11, NULL, 0, 13, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2349, 11, NULL, 0, 13, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x234a, 11, NULL, 0, 13, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x234b, 11, NULL, 0, 13, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x234c, 11, NULL, 0, 15, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x234d, 11, NULL, 0, 15, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x234e, 11, NULL, 0, 15, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x234f, 11, NULL, 0, 15, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2350, 11, NULL, 0, 15, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2351, 11, NULL, 0, 17, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2352, 11, NULL, 0, 17, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2353, 11, NULL, 0, 17, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2354, 11, NULL, 0, 17, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2355, 11, NULL, 0, 17, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2356, 11, NULL, 0, 19, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2357, 11, NULL, 0, 19, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2358, 11, NULL, 0, 19, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2359, 11, NULL, 0, 19, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x235a, 11, NULL, 0, 19, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x235b, 11, NULL, 0, 21, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x235c, 11, NULL, 0, 21, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x235d, 11, NULL, 0, 21, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x235e, 11, NULL, 0, 21, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x235f, 11, NULL, 0, 21, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2360, 11, NULL, 0, 23, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2361, 11, NULL, 0, 23, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2362, 11, NULL, 0, 23, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2363, 11, NULL, 0, 23, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2364, 11, NULL, 0, 23, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2365, 11, NULL, 0, 25, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2366, 11, NULL, 0, 25, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2367, 11, NULL, 0, 25, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2368, 11, NULL, 0, 25, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x2369, 11, NULL, 0, 25, 16, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x236a, 11, NULL, 0, 27, 8, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x236b, 11, NULL, 0, 27, 10, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x236c, 11, NULL, 0, 27, 12, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x236d, 11, NULL, 0, 27, 14, 2, 2, 15, 0, 0, 0, 0, 0},
    {0x236e, 11, NULL, 0, 27, 16, 2, 2, 15, 0, 0, 0, 0, 0},
};

static Knife::Message::TextRenderSceneInfo nameEntryTextSceneInfo = {
    0x400,
    {1, 1, 1, 1, 1, 1, 1, 1}, // BG palettes, main screen
    {1, 1, 1, 1, 1, 1, 1, 1}, // OBJ palettes, main screen
    {1, 1, 1, 1, 1, 1, 1, 1}, // BG palettes, sub screen
    {1, 1, 1, 1, 1, 1, 1, 1}, // OBJ palettes, sub screen
    {NULL}, {NULL},    // BG and OBJ screen buffers
    NULL, NULL,        // OAM buffers
    {{{0}}}, 0, 0,     // pictograms, main screen
    {{{0}}}, 0, 0,     // pictograms, sub screen
    {0}, 0, 0,         // renderer arguments, character and line spacing
    71, nameEntryTextTargets,
};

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

// nameEntryUIView::getText (0x020ae558): ids 0x2328 to 0x232d are the name characters of the view, other ids come from the
// table of the character set
s32 nameEntryUIView::getText(void *text, u32 textId, s32 language) {
    s32 slot;
    u32 handle;
    const u16 *str;
    const u16 *table;
    Knife::Message::Text *out = (Knife::Message::Text *)text;

    slot = (s32)textId - 0x2328;
    if (slot >= 0 && slot < 6) {
        handle = Knife_Message_getCESObject_021770b4(this);
        str = &name[slot];
    } else {
        table = (const u16 *)nameEntryUIView_getCharTable((s32)this, charSet);
        handle = Knife_Message_getCESObject_021770b4(table);
        str = table + (slot - 6);
    }
    out->ces = (Knife::Message::ICharacterEncodingScheme *)handle;
    out->data = str;
    out->size = 2;
    return 1;
}

// nameEntryUIView::vfunc0 (initialize, 0x020ae5bc): initialises the base view, the flags and the 0x47 name entries
void nameEntryUIView::vfunc0(void) {
    u32 off;
    u32 i;
    u8 *el;
    u32 value;
    Knife::Message::RenderTargetDesc *item;

    basedUIView::vfunc0();
    viewId = 5;
    exitState = 0;
    selIndex = 0;
    charSet = 0;
    group = 0;
    el = fileSelCtrl.bgCharBuffer;
    off = 0;
    for (i = 0; i < 0x47; i++) {
        value = off + 0x240;
        item = &nameEntryTextTargets[i];
        item->charOffset = value;
        item->widthCells = 2;
        item->heightCells = 2;
        item->area = el + (value << 5);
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

// nameEntryUIView::enter (viewWillApper, 0x020ae634): clears the input state, sets up the text renderer and puts the
// selection cursor on the selected entry
void nameEntryUIView::enter(void) {
    s32 language;

    exitState = 0;
    nameLength = 0;
    selIndex = 0;
    group = 0;
    cursorMove = 0;
    blinkTimer = 0;
    redrawTimer = 0;
    MI_CpuFill8(name, 0, sizeof(name));
    language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    MIi_CpuClearFast(0, fileSelCtrl.bgCharBuffer, 0x8000);
    nameEntryTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&nameEntryTextSceneInfo, (Knife::Message::Language)language, (Knife::Message::IExTextGetter *)(KnifeTextProvider *)this);
    UIPos2 p = nameEntryUIView_getPosFromSelIndex(this);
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

    FileSelectionTilemap *&bg1 = fileSelCtrl.bg1ScreenBuffer;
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

// nameEntryUIView::leave (viewDidDisapper, 0x020ae824): cleans up the text renderer
void nameEntryUIView::leave(void) {
    Knife_Message_CleanupTextRenderer();
}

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
        pos.y = nameEntryTabPos[idx].y + 8;
    } else {
        idx = self->selIndex + 6;
        pos.x = nameEntryTextTargets[idx].cellX * 8 + 6;
        pos.y = nameEntryTextTargets[idx].cellY * 8 + 6;
    }
    return pos;
}

// nameEntryUIView::getPosFromNameIndex (0x020ae8c0): screen position of the name entry after the last character
UIPos2 nameEntryUIView_getPosFromNameIndex(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    Knife::Message::RenderTargetDesc *item;
    UIPos2 pos;

    item = &nameEntryTextTargets[self->nameLength];
    pos.x = item->cellX * 8 + 8;
    pos.y = item->cellY * 8 + 8;
    return pos;
}

// nameEntryUIView::getTextFromIndex (0x020ae908): the character of the entry; the first six are in the view, the others
// come from the table of the language flag
u16 nameEntryUIView_getTextFromIndex(void *selfv, s32 index) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    s32 id;
    const void *table;

    id = nameEntryTextTargets[index].textId - 0x2328;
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
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], (fileSelTitlePos.x - 0x100) << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], (fileSelTitlePos.x - 0x100) << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] - 0x20) << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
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
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL]) == 0x1000) {
            if (self->nameLength == 0) {
                UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames,
                                 ANIMATION_CURVE_EASE_OUT);
            } else {
                UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12,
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
    if (self->cursorMove == 2 && UIObject_getDurationRatio(&fileSelCtrl.uiObjects[25]) == 0x1000) {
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
            UIObject_movePos(&fileSelCtrl.uiObjects[25], px, py, duration, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(&fileSelCtrl.uiObjects[38], px, py, duration, ANIMATION_CURVE_EASE_OUT);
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
    if (prevGroup != self->group && UIObject_getDurationRatio(&fileSelCtrl.uiObjects[25]) == 0x1000) {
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
            UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] - 0x20) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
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

// nameEntryUIView::vfunc1 (update, 0x020af548): runs the state of the name entry screen: 0 load, 1 slide in,
// 2 keyboard, 3 slide out, 4 check, 5 register, 6 wait, 7 slide out and pop; then draws the list objects and sends the
// text cells
void nameEntryUIView::vfunc1(void) {
    u8 **cellBufferRef;

    switch (exitState) {
    case 0:
        nameEntryUIView_loadScreen(this);
        nameEntryUIView_keybord_disp(this);
        knife_title_dialogDisp(0x839);
        exitState = 1;
        break;
    case 1:
        fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A].durationFP = 0;
        fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A].pos.x = (fileSelTitlePos.x - 0x100) << 12;
        fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A].pos.y = fileSelTitlePos.y << 12;
        fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B].durationFP = 0;
        fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B].pos.x = (fileSelTitlePos.x - 0x100) << 12;
        fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B].pos.y = fileSelTitlePos.y << 12;
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL].durationFP = 0;
        fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL].pos.x = sTopPanelPos[0] << 12;
        fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL].pos.y = (sTopPanelPos[1] - 0x20) << 12;
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL], sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].durationFP = 0;
        fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.x = sListPanelPos[0] << 12;
        fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        exitState = 2;
        break;
    case 2:
        *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B]) == 0x1000) {
            nameEntryUIView_updateCursor(this);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL]) == 0x1000) {
            basedUIView_pop_view(&fileSelCtrl);
            return;
        }
        break;
    case 4:
        nameEntryUIView_entryCheck(this);
        break;
    case 5:
        nameEntryUIView_entry_regist(this);
        break;
    case 6:
        if (messageTimer == 0) {
            if (keysPressed & 1) {
                subtask_dialogDelete();
                exitState = 2;
            }
        } else {
            messageTimer--;
        }
        break;
    case 7:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_NAME_LIST_PANEL]) == 0x1000) {
            fileSelCtrl.selectedSlot = 0;
            basedUIView_pop_view(&fileSelCtrl);
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, 0x18);
    fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, 0x17);
    cellBufferRef = &fileSelCtrl.bgCharBuffer;
    DC_FlushRange(*cellBufferRef + 0x4800, 0x2800);
    subTaskSendBgChar(1, *cellBufferRef + 0x4800, 0x4800, 0x2800);
}

// nameEntryUIView::updateScreen (0x020af7ec): sets the palette of the four keyboard tabs (selected tab, current
// keyboard, shift lit) and, when mode is not 0, sends the changed rows of the screen
void nameEntryUIView_updateScreen(void *selfv, s32 mode) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u16 on = 1;
    BGInfo *info = &fileSelCtrl.slotsA[1].info;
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
    u16 titleChars[3] = {9, 11, 13}; // one per save slot
    BGInfo *info = &fileSelCtrl.slotsA[1].info;

    set_bg_char_16_16((u8 *)info->scrChunk->rawData, 2, 2, 4, titleChars[fileSelCtrl.selectedSlot]);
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

// nameEntryUIView::IsDakuon (0x020afa1c): TRUE for the voiced kana (nameEntryDakuonChars)
s32 nameEntryUIView_IsDakuon(void *self, u16 ch) {
    const u16 *p;

    for (p = nameEntryDakuonChars; *p != 0; p++) {
        if (*p == ch) {
            return 1;
        }
    }
    return 0;
}

// nameEntryUIView::IsHanDakuon (0x020afa4c): TRUE for the semi-voiced kana (nameEntryHanDakuonChars)
s32 nameEntryUIView_IsHanDakuon(void *self, u16 ch) {
    const u16 *p;

    for (p = nameEntryHanDakuonChars; *p != 0; p++) {
        if (*p == ch) {
            return 1;
        }
    }
    return 0;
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

// nameEntryUIView::vfunc2 (finalize, 0x020afc5c): empty
void nameEntryUIView::vfunc2(void) {
}
