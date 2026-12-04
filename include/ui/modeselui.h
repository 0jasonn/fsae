#ifndef UI_MODESELUI_H
#define UI_MODESELUI_H

#include "engine/functions.h"
#include "ui/fileselui.h"
#include "ui/modeselui_view.h"
#include "ui/file_selection_buffers.h"
#include "game/setbg.h"
#include "ui/widget/uiobject.h"
#include "knife/subtask/subtask_work.h"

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

extern const ModeSelPairs data_020de784;      // yes and no rows of the remove screen
extern const ModeSelIndexTable data_020de7b0; // label UIObject pairs of the remove screen (three pairs)
extern const ModeSelIndexTable data_020de788; // oam entry pairs: {highlighted, normal}
extern const ModeSelIndexTable data_020de7d0; // UIObject pairs of the file select rows, same bytes again (used by update)
extern const ModeSelIndexTable data_020de7b8; // UIObject pairs of the file select rows (highlighted, normal), same bytes as data_020de7a8
extern const ModeSelIndexTable data_020de7a8;// UIObject pairs of the copy screen's target rows (highlighted, normal)
extern const s32 data_020de914[][2];          // x of the cursor for each copy target (data_020de918 is the table of the y values)
extern const s32 data_020de918[][2];          // y of the cursor for each copy target (same stride as data_020de914)
extern const ModeSelIndexTable data_020de7c0; // label UIObject pairs
extern const ModeSelPoint data_020de85c;      // off screen position of the two title objects
extern const s32 data_020de848;               // frames of a move (20)
extern const ModeSelPoint data_020de8fc[3];   // targets of the first three label objects
extern const ModeSelPoint data_020de92c[3];   // targets of the other label objects
extern UIObject data_0217eb2c[];              // UIObjects of the file select controller
extern const ModeSelPoint data_020de86c[2];   // cursor position of the yes and no choices of the remove screen
extern const ModeSelPoint data_020de8bc[2];   // target of the yes and no rows of the remove screen
extern UIObject data_0217ec34;                    // uiObjects[3], the cursor
extern UIObject data_0217f57c;
extern UIObject data_0217f5d4;
extern UIObject data_0217fe14;
extern s32 data_0217fe48;                     // data_0217fe14.pos.y, reached through its own pool word
extern s32 data_0217fea0;                     // data_0217fe6c.pos.y, reached through its own pool word
extern UIObject data_0217fe6c;
extern UIObject data_0217eef4;

// Work block of the subtask screens (pointer at data_0217d348): the BG screen buffer at 0x934
typedef struct ModeSelWork {
    u8 unk_00[0x934];
    u8 *bgBuffer; // 0x934
} ModeSelWork;

extern u8 data_0217a23c[];  // screen resources: palette sources at 0xb0 and 0xd0

extern "C" {
void modeSelUIView_updateCopyFileselScreen(ModeSelUIView *self);
void modeSelUIView_vfunc2(void *self);
void func_020a94a4(void *self);
}
void subtask_redraw_text(s32 index);

#endif
