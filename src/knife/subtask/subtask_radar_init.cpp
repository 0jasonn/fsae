// subTask_radar_init() (0x020a6d68, size 0x230): sets up the radar subtask screen: loads the radar background (subtask
// data 0x24), gets the radar status and draws its values into the background, then starts the fade in.
#include "engine/functions.h"
#include "engine/radar_init.h"
#include "engine/screen_globals.h"
#include "knife/subtask/subtask_data.h"
#include "knife/subtask/subtask.h"
#include "knife/app/knife_app.h"

#define WORK ((SubtaskRadarWork *)screenResources.work)

static inline void loadRadarScreen(BGInfo *info, s32 id) {
    s32 size;
    void *mem;

    info->scrBuf = (u8 *)subtaskDataTable + _get_subtask_data(id);
    size = _get_subtask_data_size(id);
    mem = EL_GetGlobalAdr(size, 0x20);
    MI_CpuCopy8(info->scrBuf, mem, size);
    info->scrBuf = mem;
    DC_FlushRange(mem, size);
    NNS_G2dGetUnpackedScreenData(info->scrBuf, &info->scrChunk);
}

static inline void drawRadarStatus(SubtaskRadarStatus *status) {
    draw_radar_stage(status->stage, WORK->nrcsData);
    draw_radar_area(status->area, WORK->nrcsData);
    draw_radar_time(status->time, WORK->nrcsData);
    draw_radar_power(status->power, WORK->nrcsData);
    draw_radar_defense(status->defense, WORK->nrcsData);
    draw_radar_speed(status->speed, WORK->nrcsData);
    draw_radar_kakera(status->kakera, WORK->nrcsData);
}

void subTask_radar_init(void) {
    SubtaskRadarStatus *status;
    BGInfo *info;

    status = &WORK->status;
    WORK->phase = 0;
    MI_CpuFill8(&WORK->status, 0, sizeof(SubtaskRadarStatus));
    status->slot[0] = status->slot[1] = status->slot[2] = status->slot[3] = -1;
    subtask_init_hblank_raster(0);
    subTask_init_vram(1);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1010;
    subTask_init_bg3(0x26, -1, 0x25);
    subTask_init_bg2(-1, 0x27, -1);
    subTask_init_bg2_lang(3, 0);
    info = &screenResources.bg[2].info;
    loadRadarScreen(info, 0x24);
    WORK->nrcsData = (u8 *)info->scrChunk->rawData;
    GetSubtaskRadarStatus(status);
    drawRadarStatus(status);
    DC_FlushRange((u8 *)info->scrChunk->rawData, info->scrChunk->szByte);
    GXS_LoadBG2Scr((u8 *)info->scrChunk->rawData, 0, info->scrChunk->szByte);
    MI_WaitDma(OamRing_dmaNo);
    subTask_init_obj(-1, 0x28, -1, -1);
    subTask_init_obj_lang(4, 0);
    Knife_Message_setPendingPtr(8);
    {
        KnifeApp *app = KnifeApp_getInstance();
        app->wirelessIcon.x = 0x18;
        app->wirelessIcon.charNo = 0xa8;
    }
    subTask_setupBuffer(0);
    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1c00;
    eff_fade_in_init(0x888);
}
