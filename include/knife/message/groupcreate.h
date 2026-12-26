#ifndef KNIFE_MESSAGE_GROUPCREATE_H
#define KNIFE_MESSAGE_GROUPCREATE_H

#include "ui/shared_menu_state.h"
#include "engine/functions.h"
#include "ui/groupcreateui.h"
#include "knife/message/groupcreateui_move.h"
#include "ui/fileselui.h"
#include "ui/widget/uiobject.h"
#include "knife/subtask/subtask_dialog.h"
#include "game/clamp_api.h"
#include "game/keyread.h"

// The two OAM entry indices per list row of groupCreateUIView_update (rodata groupCreate_oamRowTable): [row][selected ? 0 : 1]
typedef struct GroupCreateOamRows {
    u8 index[2][2];
} GroupCreateOamRows;

// Screen position of the cursor for each choice (rodata groupCreate_cursorPosTable, 8 bytes per choice)
typedef struct GroupCreateCursorPos {
    s32 x;
    s32 y;
} GroupCreateCursorPos;

extern const GroupCreateOamRows groupCreate_oamRowTable;
extern const GroupCreateCursorPos groupCreate_cursorPosTable[];
extern const s32 uiWaitDialog_position[]; // position of the wait dialog object (x, y in pixels)

extern u32 opTitleState;
#include "engine/effect_state.h"

void MachiukeStart(void);

extern "C" {
void groupCreateUIView_update(GroupCreateUIView *self);
s32 Knife_Comm_WirelessManager_getConnectResult(void *manager);
void subtask_dialogDelete(void);
}

#endif
