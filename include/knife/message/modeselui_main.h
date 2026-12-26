#ifndef KNIFE_MESSAGE_MODESELUI_MAIN_H
#define KNIFE_MESSAGE_MODESELUI_MAIN_H

#include "engine/functions.h"
#include "ui/modeselui.h"
#include "ui/modeselui_view.h"
#include "ui/view_motion.h"
#include "ui/fileselui_view.h"
#include "ui/fileselui_move.h"
#include "ui/fileselui.h"
#include "ui/widget/uiobject.h"
#include "game/clamp_api.h"
#include "game/fs_api.h"
#include "knife/subtask/subtask_dialog.h"
#include "game/keyread.h"

// For each of the three items the neighbour reached by the d-pad: [item][up, down, left, right], -1 for none
typedef struct ModeSelNeighbors {
    s8 next[12];
} ModeSelNeighbors;

extern const ModeSelIndexTable modeSel_oamPairTable; // oam entry pairs {highlighted, normal}
extern const ModeSelIndexTable modeSel_objectPairTable; // UIObject pairs (visibility flag of the item and its label)
extern const ModeSelNeighbors modeSel_neighborTable;
extern const ModeSelPoint modeSel_cursorPosTable[]; // cursor position of each item
extern UIObject fileSelTopPanel;     // uiObjects[4] of the file select controller
extern u8 data_02180c2d;           // the focused file slot

extern "C" {
s32 modeSelUIView_updateMain(void *self);
void subtask_dialogDelete(void);
}

#endif
