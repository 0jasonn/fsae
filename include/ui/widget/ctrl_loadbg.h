#ifndef UI_WIDGET_CTRL_LOADBG_H
#define UI_WIDGET_CTRL_LOADBG_H

// Background resource loader and the helpers it calls.

#include "engine/functions.h"
#include "engine/res_player_api.h"
#include "types.h"
#include "ui/widget/ctrl_find_api.h"

extern "C" {
void BgLoad_Resources(s32 index, s32 a, s32 b, s32 c, s32 d, s32 e);
void Ctrl_loadBgResources(void);
}

#endif
