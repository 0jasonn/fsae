#ifndef KNIFE_MESSAGE_GROUPCREATE_H
#define KNIFE_MESSAGE_GROUPCREATE_H

#include "ui/shared_menu_state.h"
#include "engine/functions.h"
#include "engine/effect_state.h"
#include "ui/groupcreateui.h"
#include "ui/view_motion.h"
#include "ui/fileselui.h"
#include "ui/widget/uiobject.h"
#include "knife/subtask/subtask_dialog.h"
#include "game/clamp_api.h"
#include "game/keyread.h"

extern u32 opTitleState;

void MachiukeStart(void);

extern "C" {
s32 Knife_Comm_WirelessManager_getConnectResult(void *manager);
}

#endif
