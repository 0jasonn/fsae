#ifndef KNIFE_SUBTASK_SUBTASK_RADAR_API_H
#define KNIFE_SUBTASK_SUBTASK_RADAR_API_H

// Functions of the radar subtask (src/knife/subtask/subtask_radar*.cpp).

#include "engine/entity.h"

extern "C" {
void subTask_radar(void);
void subTask_radar_end(void);
void draw_radar_player_pos(s32 player, s32 x, s32 y, s32 slot, bool isLocal);  // 0x020a6a50
}

extern s32 radarDrawState[2];  // radar state: [0] player whose marker is drawn first, [1] frame counter (0 to 23)

#endif
