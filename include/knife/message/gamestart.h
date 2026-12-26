#ifndef KNIFE_MESSAGE_GAMESTART_H
#define KNIFE_MESSAGE_GAMESTART_H

#include "engine/functions.h"
#include "ui/session_flags.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/game_start.h"
#include "ui/widget/uiobject.h"
#include "engine/res_player_api.h"
#include "engine/res_chunk_b_api.h"
#include "game/eff.h"

// u8 index tables of the start screen cells
typedef struct StartCellIds {
    u8 ids[4];
} StartCellIds;

extern s8 gameStartMode;     // start screen mode (0 none, 1 title, 2 first run)
extern s32 data_0217d188;
#include "engine/screen_globals.h"
extern const StartCellIds gameStart_cellIdTable;

extern "C" {
void subtask_init_hblank_raster(s32 mode);
void subTask_game_start_init_vram(s32 mode);
void subTask_init_bg3(int a, int b, int c);
void subTask_init_obj_lang(int a, int b);
void initCellAnimation(void *obj, s32 index1, s32 index2);
void ResPlayer_SeekAndRefresh(void *entry, s32 value);
void subTask_game_start_init(void);
}
void subTask_game_start(void);

#endif
