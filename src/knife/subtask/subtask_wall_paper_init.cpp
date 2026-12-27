#include "engine/functions.h"
#include "engine/radar_init.h"
#include "engine/res_chunk_b_api.h"
#include "engine/res_player_api.h"
#include "engine/screen_globals.h"
#include "game/bg_info.h"
#include "knife/app/knife_app.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_data.h"
#include "knife/subtask/subtask_init.h"
#include "knife/subtask/subtask_work.h"
#include "ui/lobby.h"
#include "ui/setuptext.h"

static inline void SetSlotPos(SubtaskStatusSlot *slot, s32 x, s32 y) {
    slot->x = x << 12;
    slot->y = y << 12;
}

static inline void ClearPhase(SubtaskStatusWork *&work) {
    work->indicatorCountdown = 0;
    work->indicatorCountdownAlt = 0;
}

// subTask_wall_paper_init (0x0209d78c): sets up the wall paper screen: the background and object resources, the four
// player panels with their link markers, the text renderer and the fade in
void subTask_wall_paper_init(void) {
    ClearPhase(screenResources.work);
    subTask_init_vram(0);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1010;
    screenResources.slideX[0] = 0;
    screenResources.slideX[1] = 0;
    screenResources.slideX[2] = 0;
    screenResources.slideX[3] = 0;
    screenResources.gameStartChoice = 0;
    screenResources.unk_2f68 = -1;
    screenResources.unk_2f6c = 0;
    screenResources.unk_2f70 = 0;
    subTask_init_bg3(0x2c, -1, 0x2d);
    subTask_init_bg2(0x12, 0x13, 0x14);
    subTask_init_bg2_lang(0, 0x2000);

    BGInfo *bg = &screenResources.bg[1].info;
    bg->scrBuf = (u8 *)subtaskDataTable + _get_subtask_data(0x15);
    s32 size = _get_subtask_data_size(0x15);
    void *buffer = EL_GetGlobalAdr(size, 0x20);
    MI_CpuCopy8(bg->scrBuf, buffer, size);
    bg->scrBuf = buffer;
    NNS_G2dGetUnpackedScreenData(buffer, &bg->scrChunk);
    DC_FlushRange((u8 *)bg->scrChunk->rawData, bg->scrChunk->szByte);
    subTaskSendScr(1, (u8 *)bg->scrChunk->rawData, 0, bg->scrChunk->szByte);
    subTask_setupBuffer(0);
    subTask_init_obj(0x17, 0x1a, 0x1b, 0x1c);
    subTask_init_obj_lang(1, 0x2000);

    OBJInfo *cellInfo = &screenResources.objInfo;
    for (s32 i = 0; i < 4; i++) {
        SubtaskStatusSprite *sprite = &screenResources.sprites[i];
        SubtaskStatusSlot *slot = &screenResources.slots[i];
        SetSlotPos(slot, 0x2c, i * 0x20 + 0x30);
        sprite->baseChar = i;
        sprite->animStep = 0x1000;
        sprite->anim = (NNSG2dCellAnimation *)subTask_GetNewCellAnimation((s32 *)&sprite->cellAnimIndex);
        ResPlayer_Start((u8 *)sprite->anim, NNS_G2dGetAnimSequenceByIdx(cellInfo->animBank, sprite->baseChar),
                        cellInfo->cellBank);
    }

    s32 language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    *(u8 **)(lobbyTextSceneInfo + 0x38) = (u8 *)screenResources.bg[1].info.scrChunk->rawData;
    Knife::Message::SetupTextRenderer((const Knife::Message::TextRenderSceneInfo *)lobbyTextSceneInfo,
                                      (Knife::Message::Language)language, NULL);
    Knife_Message_setPendingPtr(0x100);
    KnifeApp *app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.charNo = 0;
    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1e00;
    eff_fade_in_init(0x1000);
}
