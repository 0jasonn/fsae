#ifndef UI_MODESELUI_H
#define UI_MODESELUI_H

#include "engine/functions.h"
#include "knife/subtask/subtask.h"
#include "ui/fileselui.h"
#include "ui/modeselui_view.h"
#include "ui/file_selection_buffers.h"
#include "game/setbg.h"
#include "ui/widget/uiobject.h"
#include "knife/subtask/subtask_work.h"
#include "ui/view_motion.h"

// Six UIObject / OAM indices of the mode select screen (three pairs)
typedef struct ModeSelIndexTable {
    u8 ids[6];
} ModeSelIndexTable;

// Position of an UIObject in whole pixels
typedef struct ModeSelPoint {
    s32 x;
    s32 y;
} ModeSelPoint;

// Two pairs (highlighted, normal) of UIObject / OAM indices of the remove screen's yes and no rows
typedef struct ModeSelPairs {
    u8 pair[2][2];
} ModeSelPairs;

extern const ModeSelPairs modeSelRemoveYesNoIds;      // yes and no rows of the remove screen
extern const ModeSelIndexTable modeSelRemoveRowIds; // label UIObject pairs of the remove screen (three pairs)
extern const ModeSelIndexTable modeSelLeaveButtonIds; // oam entry pairs: {highlighted, normal}
extern const ModeSelIndexTable fileSelUpdateRowIds; // UIObject pairs of the file select rows, same bytes again (used by update)
extern const ModeSelIndexTable fileSelMoveRowIds; // UIObject pairs of the file select rows (highlighted, normal), same bytes as modeSelCopyRowIds
extern const ModeSelIndexTable modeSelCopyRowIds;// UIObject pairs of the copy screen's target rows (highlighted, normal)
extern const s32 fileSelCursorPosX[][2];          // x of the cursor for each copy target (fileSelCursorPosY is the table of the y values)
extern const s32 fileSelCursorPosY[][2];          // y of the cursor for each copy target (same stride as fileSelCursorPosX)
extern const ModeSelIndexTable modeSelLeaveRowIds; // label UIObject pairs
extern const ModeSelPoint fileSelTitlePos;      // off screen position of the two title objects
extern const ModeSelPoint fileSelLabelPos[];    // targets of the first three label objects
extern const ModeSelPoint fileSelRowPos[3];   // targets of the other label objects
extern const ModeSelPoint modeSelRemoveCursorPos[2];   // cursor position of the yes and no choices of the remove screen
extern const ModeSelPoint modeSelRemoveYesNoPos[2];   // target of the yes and no rows of the remove screen
extern UIObject fileSelCursorObject;                    // uiObjects[3], the cursor
extern UIObject modeSelCopyPanel;
extern UIObject modeSelRemovePanel;
extern UIObject fileSelTitleObjectA;
extern s32 fileSelTitleObjectAPosY;                     // fileSelTitleObjectA.pos.y, reached through its own pool word
extern s32 fileSelTitleObjectBPosY;                     // fileSelTitleObjectB.pos.y, reached through its own pool word
extern UIObject fileSelTitleObjectB;
extern UIObject modeSelButtonObject;

// Work block of the subtask screens (pointer at subTaskWork): the BG screen buffer at 0x934
typedef struct ModeSelWork {
    u8 unk_00[0x934];
    u8 *bgBuffer; // 0x934
} ModeSelWork;

#include "engine/screen_globals.h"

extern "C" {
void modeSelUIView_updateCopyFileselScreen(ModeSelUIView *self);
void modeSelUIView_vfunc2(void *self);
void modeSelUIView_moveOut(void *self);
}

#endif
