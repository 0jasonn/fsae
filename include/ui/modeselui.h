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
#include "engine/screen_globals.h"


// Work block of the subtask screens (pointer at subTaskWork): the BG screen buffer at 0x934
typedef struct ModeSelWork {
    u8 unk_00[0x934];
    u8 *bgBuffer; // 0x934
} ModeSelWork;

#endif
