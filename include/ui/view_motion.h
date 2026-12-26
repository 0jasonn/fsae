#ifndef UI_VIEW_MOTION_H
#define UI_VIEW_MOTION_H

#include "types.h"
#include "ui/widget/uiobject.h"

// Shared durations and pixel positions for the file-selection child views.
extern const s32 sTopPanelHiddenY;
extern const s32 sViewMoveFrames;
extern const s32 sPanelMoveFrames;
extern const s32 sListPanelHiddenY;
extern const s32 sPanelLeaveFrames;
extern const s32 sViewLeaveFrames;
// Pixel position (x, y) of the list panel. mwccarm orders the loads of the last UIObject_movePos of the move functions by
// this declaration: they only match with an unsized array, and not with the address name.
extern const s32 sListPanelPos[]; // 0x020de84c
extern const s32 sTopPanelPos[]; // unsized: the load order of nameEntryUIView_moveOut depends on it

// Shared list panel in fileSelUIViewCtrl's UIObject storage.
extern UIObject fileSelListPanel;
// List object of the name entry screen (uiObjects[24]).
extern UIObject nameEntryListPanel;

#endif
