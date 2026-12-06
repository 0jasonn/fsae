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

// The two OAM entry indices per list row of groupCreateUIView_update (rodata data_020de77c): [row][selected ? 0 : 1]
typedef struct GroupCreateOamRows {
    u8 index[2][2];
} GroupCreateOamRows;

// Screen position of the cursor for each choice (rodata data_020de8ac, 8 bytes per choice)
typedef struct GroupCreateCursorPos {
    s32 x;
    s32 y;
} GroupCreateCursorPos;

extern const GroupCreateOamRows data_020de77c;
extern const GroupCreateCursorPos data_020de8ac[];
extern const s32 data_020de854[2]; // position of the wait dialog object (x, y in pixels)

extern u32 opTitleState;
#include "engine/effect_state.h"
extern u16 data_0212c510;

void MachiukeStart(void);

extern "C" {
void groupCreateUIView_update(GroupCreateUIView *self);
s32 Knife_Comm_WirelessManager_getConnectResult(void *manager);
void func_020ac038(s32 a, s32 b, s32 c, s32 d);
void subtask_dialogDelete(void);
}

#endif
