// Subtask common code (0x0209d690 to 0x0209de18): releasing the slot and object blocks, the wall paper screen, the
// transfer queues to the sub screen, the sub BG scroll reset, the clear screen buffer and the action dispatch.

#include "engine/functions.h"
#include "knife/subtask/subtask_data.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "engine/screen_globals.h"
#include "engine/radar_init.h"
#include "engine/res_chunk_b_api.h"
#include "engine/res_player_api.h"
#include "game/bg_info.h"
#include "knife/app/knife_app.h"
#include "knife/subtask/subtask_init.h"
#include "knife/subtask/subtask_work.h"
#include "ui/lobby.h"
#include "ui/setuptext.h"
#include "knife/subtask/subtask_bg_offset.h"

// subTask_free_slot (0x0209d690): frees the two pointer slots of entry index (each slot is a pointer and a size word)
void subTask_free_slot(s32 index) {
    u32 *slot = (u32 *)&screenResources.bg[index];

    if (slot[0] != 0) {
        GlobalFree((void *)slot[0]);
        slot[0] = 0;
        slot[1] = 0;
    }
    if (slot[2] != 0) {
        GlobalFree((void *)slot[2]);
        slot[2] = 0;
        slot[3] = 0;
    }
    if (slot[4] != 0) {
        GlobalFree((void *)slot[4]);
        slot[4] = 0;
        slot[5] = 0;
    }
    if (slot[6] != 0) {
        GlobalFree((void *)slot[6]);
        slot[6] = 0;
        slot[7] = 0;
    }
}

// Frees the palette, character, cell and animation buffers of an OBJInfo that are allocated.
void subTask_free_objinfo(OBJInfo *info) {
    if (info->palBuf != 0) {
        GlobalFree(info->palBuf);
        info->palBuf = 0;
    }
    if (info->charBuf != 0) {
        GlobalFree(info->charBuf);
        info->charBuf = 0;
    }
    if (info->langCharBuf != 0) {
        GlobalFree(info->langCharBuf);
        info->langCharBuf = 0;
    }
    if (info->cellBuf != 0) {
        GlobalFree(info->cellBuf);
        info->cellBuf = 0;
        info->cellBank = 0;
    }
    if (info->animBuf != 0) {
        GlobalFree(info->animBuf);
        info->animBuf = 0;
    }
}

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
        sprite->anim = subTask_GetNewCellAnimation((s32 *)&sprite->cellAnimIndex);
        NNS_G2dInitCellAnimation(sprite->anim, NNS_G2dGetAnimSequenceByIdx(cellInfo->animBank, sprite->baseChar),
                        cellInfo->cellBank);
    }

    s32 language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    lobbyTextSceneInfo.objBuffers[1] = screenResources.bg[1].info.scrChunk->rawData;
    Knife::Message::SetupTextRenderer(&lobbyTextSceneInfo,
                                      (Knife::Message::Language)language, NULL);
    Knife_Message_setPendingPtr(0x100);
    KnifeApp *app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.charNo = 0;
    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1e00;
    eff_fade_in_init(0x1000);
}

// Ends the wall paper sub task: frees the slots, OBJ data and text renderer and stops sending; fades out unless the
// lobby leaves for its next screen 2.
void subTask_wall_paper_end(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
    }
    ClearCellDrawn();
    subTask_free_objinfo(&screenObjInfo);
    Knife_Message_CleanupTextRenderer();
    subTaskSendStop();
    if (screenFlags.lobbyResult == 1 && (s8)screenFlags.lobbyNextScreen == 2) {
        return;
    }
    eff_fade_out_init(0x1000);
}

// subTask_wallpaper_request (0x0209da28): bumps the frame counter of the work block
// and redraws the status wallpaper with mode 2.
void subTask_wallpaper_request(void) {
    screenFlags.work->frameCount += 1;
    subtask_draw_status_wallpaper(0, 2);
}

// subTaskSendStopScr (0x0209da54): clears the single request of index.
void subTaskSendStopScr(s16 index) {
    ScreenTransfer *entry = &screenResources.bgScreen[index];
    entry->size = 0;
    entry->offset = 0;
    entry->src = 0;
}

// subTaskSendScr (0x0209da7c): sets the single request of index.
void subTaskSendScr(s16 index, void *data, u32 offset, u32 size) {
    ScreenTransfer *entry = &screenResources.bgScreen[index];
    entry->size = size;
    entry->offset = offset;
    entry->src = data;
}

extern "C" volatile u32 data_0217d250[];
extern "C" volatile ScreenTransfer data_0217d260[][3];
extern "C" volatile u32 data_0217d2f0;
extern "C" volatile ScreenTransfer data_0217d2f4[];
extern "C" volatile u32 data_0217d1e8;
extern "C" volatile ScreenTransfer data_0217d1ec[];
extern "C" volatile u32 data_0217d21c;
extern "C" volatile ScreenTransfer data_0217d220[];

// Queues a character data transfer to sub BG index for the next VBlank (at most 3 per BG).
void subTaskSendBgChar(s16 index, void *data, u32 offset, u32 size) {
    volatile ScreenTransfer *entry;
    u32 count = data_0217d250[index];

    if (count <= 2) {
        entry = &data_0217d260[index][count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        data_0217d250[index] = data_0217d250[index] + 1;
    }
}

// Queues an OBJ character data transfer for the next VBlank (at most 2).
void subTaskSendObjChar(void *data, u32 offset, u32 size) {
    volatile u32 *counter = &data_0217d2f0;
    u32 count = *counter;
    volatile ScreenTransfer *entry;

    if (count <= 1) {
        entry = &data_0217d2f4[count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        *counter = *counter + 1;
    }
}

// Queues a BG palette transfer for the next VBlank (at most 4).
void subTaskSendBgPlt(void *data, u32 offset, u32 size) {
    volatile u32 *counter = &data_0217d1e8;
    u32 count = *counter;
    volatile ScreenTransfer *entry;

    if (count <= 3) {
        entry = &data_0217d1ec[count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        *counter = *counter + 1;
    }
}

// Queues an OBJ palette transfer for the next VBlank (at most 4).
void subTaskSendObjPlt(void *data, u32 offset, u32 size) {
    volatile u32 *counter = &data_0217d21c;
    u32 count = *counter;
    volatile ScreenTransfer *entry;

    if (count <= 3) {
        entry = &data_0217d220[count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        *counter = *counter + 1;
    }
}

// subTaskSendStop (0x0209dbc8): clears the transfer queues and the two status words.
void subTaskSendStop(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        *(u32 *)(((u8 *)&screenResources) + i * 12 + 0x2f7c) = 0;
        *(u32 *)(((u8 *)&screenResources) + i * 4 + 0x3014) = 0;
    }
    screenResources.bgPaletteCount = 0;
    screenResources.objPaletteCount = 0;
    screenFlags.objCharCount = 0;
}

// Sets the scroll of a sub-screen background, as G2S_SetBGnOffset does
static inline void SubBg_setOffset(volatile u32 *reg, s32 x, s32 y) {
    *reg = (u32)((x & 0x1ff) | ((y << 16) & 0x01ff0000));
}

// subTaskSetBG0Offset_reset: scrolls sub BG0 back to the origin
void subTaskSetBG0Offset_reset(void) {
    s32 *x = &screenResources.panelPos[0].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[0].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001010, *x, *y);
}

// subTaskSetBG1Offset_reset: scrolls sub BG1 back to the origin
void subTaskSetBG1Offset_reset(void) {
    s32 *x = &screenResources.panelPos[1].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[1].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001014, *x, *y);
}

// subTaskSetBG2Offset_reset: scrolls sub BG2 back to the origin
void subTaskSetBG2Offset_reset(void) {
    s32 *x = &screenResources.panelPos[2].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[2].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001018, *x, *y);
}

// subTaskSetBG3Offset_reset: scrolls sub BG3 back to the origin
void subTaskSetBG3Offset_reset(void) {
    s32 *x = &screenResources.panelPos[3].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[3].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x0400101c, *x, *y);
}

extern EntityFunc subtaskActionFuncs[];
extern u32 subtaskClearScreenReady;
extern u8 subtaskClearScreen[];

// subTask_setupBuffer (0x0209dd44): clears the 2 KB buffer once, flushes it and runs the variant for mode.
void subTask_setupBuffer(u32 mode) {
    if (subtaskClearScreenReady == 0) {
        MIi_CpuClearFast(0, subtaskClearScreen, 0x800);
        subtaskClearScreenReady = 1;
    }
    DC_FlushRange(subtaskClearScreen, 0x800);
    switch (mode) {
    case 0:
        GXS_LoadBG0Scr(subtaskClearScreen, 0, 0x800);
        break;
    case 1:
        GXS_LoadBG1Scr(subtaskClearScreen, 0, 0x800);
        break;
    case 2:
        GXS_LoadBG2Scr(subtaskClearScreen, 0, 0x800);
        break;
    case 3:
        GXS_LoadBG3Scr(subtaskClearScreen, 0, 0x800);
        break;
    }
}

// subTask_dispatch (0x0209ddfc): calls the action handler selected by e->action.
void subTask_dispatch(Entity *e) {
    subtaskActionFuncs[e->action](e);
}
