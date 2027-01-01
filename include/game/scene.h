#ifndef GAME_SCENE_H
#define GAME_SCENE_H

#include "engine/misc.h"
#include "game/pause_req.h"
#include "game/area_origin.h"
#include "knife/message/selectiondialog.h"
#include "knife/comm/msgscrn.h"

extern u32 opTitleState;

void OpeningTaskFinalzie(void);
void ObjMoveInit(void);

#include "engine/cockpit_state.h"
#include "engine/vblank_request.h"
#include "engine/com_work.h"
#include "engine/palette_buff.h"
#include "game/keyread.h"
extern u8 titleDialogBuffer[];

extern const u8 part05_blocks_set[];
extern const u8 part05_blocks_clear[];
extern const u8 part18_blocks_set[];
extern const u8 part18_blocks_clear[];
extern const u8 part30_blocks_set[];
extern const u8 part30_blocks_clear[];
extern u8 pauseDialogBuffer[];

#endif
