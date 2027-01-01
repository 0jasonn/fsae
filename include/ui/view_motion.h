#ifndef UI_VIEW_MOTION_H
#define UI_VIEW_MOTION_H

#include "types.h"
#include "ui/widget/uiobject.h"

// Durations (frames) and pixel positions of the objects of the file select screens, defined in ui/fileselui.cpp.
// The tables are declared without a size: the load order of the move functions depends on it.

extern const s32 sTopPanelHiddenY;  // offset of the hidden top panel
extern const s32 sListPanelHiddenY; // offset of the hidden list panel
extern const s32 sViewMoveFrames;
extern const s32 sViewLeaveFrames;
extern const s32 sPanelMoveFrames;
extern const s32 sPanelLeaveFrames;
extern const s32 sTopPanelPos[];  // x, y
extern const s32 sListPanelPos[]; // x, y
extern const s32 uiWaitDialog_position[]; // x, y of the wait dialog object

extern const UIPos2 fileSelTitlePos;    // the two title objects
extern const UIPos2 fileSelLabelPos[];  // the first three label objects
extern const UIPos2 fileSelRowPos[];    // the three file rows
extern const UIPos2 fileSelCursorPos[]; // the cursor beside each file
extern const UIPos2 modeSelButtonPos[]; // the three mode buttons
extern const UIPos2 modeSel_cursorPosTable[];
extern const UIPos2 modeSelRemoveYesNoPos[]; // the yes and no rows of the remove screen
extern const UIPos2 modeSelRemoveCursorPos[];
extern const UIPos2 playStyleSel_slidePositionTable[]; // the two rows of the play style screen
extern const UIPos2 playStyleSel_cursorPosTable[];
extern const UIPos2 groupCreate_slidePositionTable[]; // the two rows of the group create screen
extern const UIPos2 groupCreate_cursorPosTable[];

// Shared list panel in fileSelUIViewCtrl's UIObject storage.
extern UIObject fileSelListPanel;
// List object of the name entry screen (uiObjects[24]).
extern UIObject nameEntryListPanel;

#endif
