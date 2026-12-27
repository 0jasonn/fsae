#ifndef UI_NAMEENTRYUI_H
#define UI_NAMEENTRYUI_H

#include "types.h"
#include "ui/widget/uiobject.h"
#include "knife/message/rtinfo.h"
#include "engine/screen_globals.h"

class nameEntryUIView;

typedef struct NameEntryLoadTable {
    u16 entry[3];
} NameEntryLoadTable;

extern const NameEntryLoadTable nameEntrySlotCharTable;
extern const UIPos2 nameEntryTabPos[]; // positions of the four keyboard tabs
extern BGInfo nameEntryBgInfo; // = fileSelCtrl.slotsA[1].info
extern Knife::Message::TextRenderSceneInfo nameEntryTextSceneInfo; // text render scene of the name entry screen

extern "C" {
void nameEntryUIView_updateScreen(void *self, s32 mode);
void nameEntryUIView_loadScreen(void *self);
void nameEntryUIView_moveOut(void *self);
UIPos2 nameEntryUIView_getPosFromSelIndex(void *self);
void nameEntryUIView_viewWillApper(nameEntryUIView *self);
void nameEntryUIView_pushAKey(void *self);
UIPos2 nameEntryUIView_getPosFromNameIndex(void *self);
void nameEntryUIView_updateCursor(void *self);
}

// These keep their C++ linkage.
u16 nameEntryUIView_getSelectedText(void *self);
u16 nameEntryUIView_jpMojiCheck(void *self, u16 ch);
void nameEntryUIView_backspace(void *self);
void nameEntryUIView_changeCharSet(void *self);
void nameEntryUIView_clampGroup(void *self, s8 *group);
s32 nameEntryUIView_getCursorGroup(void *self, s32 row, s32 column);

#endif
