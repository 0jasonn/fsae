#include "engine/functions.h"
#include "ui/nameentryui.h"
#include "ui/modeselui.h"
#include "ui/view_motion.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "ui/widget/uiobject.h"
#include "ui/shared_menu_state.h"
#include "ui/view_construction.h"

// Functions in this file (provisional name for a func_ address):
//   nameEntryUIView_cleanupText nameEntryUIView_cleanupText (0x020ae824): tail call to Knife_Message_CleanupTextRenderer (0x020a2d30)

// nameEntryUIView_cleanupText (0x020ae824): jumps to the cleanup of the text renderer
void nameEntryUIView_cleanupText(void) {
    Knife_Message_CleanupTextRenderer();
}

// Functions in this file (original names from the debug build):
//   nameEntryUIView::getPosFromSelIndex() const (0x020ae830), nameEntryUIView::getPosFromNameIndex() const (0x020ae8c0),
//   nameEntryUIView::getTextFromIndex(long) const (0x020ae908), nameEntryUIView_getSelectedText (0x020ae954, provisional name
//   nameEntryUIView_getSelectedText: the text of the entry at the cursor index)

extern u8 nameEntryTabPosY[];

extern "C" {
u16 nameEntryUIView_getTextFromIndex(void *self, s32 index);
const void *Knife_Comm_selectDataTable(s32 unused, s32 flag);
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
    table = Knife_Comm_selectDataTable((s32)self, self->charSet);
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
