#include "engine/functions.h"
#include "global.h"
#include "engine/cockpit_state.h"
#include "engine/data_0212c500.h"
#include "engine/radar_init.h"
#include "knife/subtask/subtask_radar_api.h"

extern u8 data_0212c4e4;      // scene mode, 2 while a stage runs
extern s32 data_0217e2cc[2];  // radar state: [0] player whose marker is drawn first, [1] frame counter (0 to 23)

// subTask_radar() (0x020a6ff0): updates and draws the radar screen. Redraws the numbers on the BG data, sends it to
// the screen, and while a stage runs draws the player markers (the starting player rotates every frame so a marker that
// does not fit in the OAM drops out in turn) and the goal marker.
void subTask_radar(void) {
    SubtaskRadarStatus *status = &((SubtaskRadarBlock *)((u8 *)data_0217d348 + 0xb4))->status;
    RadarBgBlock *bg = (RadarBgBlock *)data_0217a2f8;
    s32 i;
    s32 index;
    s32 x;
    s32 y;
    s32 first;

    GetSubtaskRadarStatus(status);
    ((SubtaskRadarWork *)data_0217d348)->nrcsData = bg->cObj + 0xc;
    draw_radar_time(status->time, ((SubtaskRadarWork *)data_0217d348)->nrcsData);
    draw_radar_power(status->power, ((SubtaskRadarWork *)data_0217d348)->nrcsData);
    draw_radar_defense(status->defense, ((SubtaskRadarWork *)data_0217d348)->nrcsData);
    draw_radar_speed(status->speed, ((SubtaskRadarWork *)data_0217d348)->nrcsData);
    draw_radar_kakera(status->kakera, ((SubtaskRadarWork *)data_0217d348)->nrcsData);
    DC_FlushRange(((SubtaskRadarWork *)data_0217d348)->nrcsData, *(s32 *)(bg->cObj + 8));
    BgScr_CopyBG2(((SubtaskRadarWork *)data_0217d348)->nrcsData, 0, *(s32 *)(bg->cObj + 8));
    MI_WaitDma(OamRing_dmaNo);
    if (data_0212c4e4 != 2) {
        return;
    }
    if ((u8)(data_0212c500 + 0xf7) > 1) {
        return;
    }
    if (cockpitState.mode == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        index = (data_0217e2cc[0] + i) % 4;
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
    first = data_0217e2cc[0];
    for (i = 0; i < 4; i++) {
        first = (first + 1) % 4;
        data_0217e2cc[0] = first;
        if (status->present[first] != 0) {
            break;
        }
    }
    if (status->unk_60 != 0 || status->unk_64 != 0) {
        draw_radar_goal_pos(status->unk_60, status->unk_64);
    }
    data_0217e2cc[1] = (data_0217e2cc[1] + 1) % 24;
}
