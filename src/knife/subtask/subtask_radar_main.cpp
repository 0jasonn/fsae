#include "engine/functions.h"
#include "global.h"
#include "engine/cockpit_state.h"
#include "engine/task_state.h"
#include "engine/radar_init.h"
#include "knife/subtask/subtask_radar_api.h"
#include "engine/screen_globals.h"


// subTask_radar() (0x020a6ff0): updates and draws the radar screen. Redraws the numbers on the BG data, sends it to
// the screen, and while a stage runs draws the player markers (the starting player rotates every frame so a marker that
// does not fit in the OAM drops out in turn) and the goal marker.
void subTask_radar(void) {
    SubtaskRadarStatus *status = &((SubtaskRadarBlock *)((u8 *)subTaskWork + 0xb4))->status;
    RadarBgBlock *bg = (RadarBgBlock *)&screenResources.bg[2];
    s32 i;
    s32 index;
    s32 x;
    s32 y;
    s32 first;

    GetSubtaskRadarStatus(status);
    ((SubtaskRadarWork *)subTaskWork)->nrcsData = bg->cObj + 0xc;
    draw_radar_time(status->time, ((SubtaskRadarWork *)subTaskWork)->nrcsData);
    draw_radar_power(status->power, ((SubtaskRadarWork *)subTaskWork)->nrcsData);
    draw_radar_defense(status->defense, ((SubtaskRadarWork *)subTaskWork)->nrcsData);
    draw_radar_speed(status->speed, ((SubtaskRadarWork *)subTaskWork)->nrcsData);
    draw_radar_kakera(status->kakera, ((SubtaskRadarWork *)subTaskWork)->nrcsData);
    DC_FlushRange(((SubtaskRadarWork *)subTaskWork)->nrcsData, *(s32 *)(bg->cObj + 8));
    GXS_LoadBG2Scr(((SubtaskRadarWork *)subTaskWork)->nrcsData, 0, *(s32 *)(bg->cObj + 8));
    MI_WaitDma(OamRing_dmaNo);
    if (taskId != 2) {
        return;
    }
    if ((u8)(taskStep + 0xf7) > 1) {
        return;
    }
    if (cockpitState.mode == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        index = (radarDrawState[0] + i) % 4;
        if (status->present[index] != 0) {
            x = status->pos[index].x;
            y = status->pos[index].y;
            if (x != 0 || y != 0) {
                draw_radar_player_pos(index, x, y, status->slot[index], status->player == index);
            }
            if (status->slot[index] >= 0) {
                status->slot[index]++;
                if (status->slot[index] >= 0x30) {
                    status->slot[index] = -1;
                }
            }
        }
    }
    first = radarDrawState[0];
    for (i = 0; i < 4; i++) {
        first = (first + 1) % 4;
        radarDrawState[0] = first;
        if (status->present[first] != 0) {
            break;
        }
    }
    if (status->goalX != 0 || status->goalY != 0) {
        draw_radar_goal_pos(status->goalX, status->goalY);
    }
    radarDrawState[1] = (radarDrawState[1] + 1) % 24;
}
