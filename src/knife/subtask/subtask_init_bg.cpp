#include "engine/functions.h"
#include "knife/subtask/subtask_data.h"
#include "knife/subtask/subtask.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask_init_bg.h"
#include "sdk/gx/gx_load.h"
#include "engine/screen_globals.h"

extern "C" void subTask_init_bg3(int charId, int palId, int scrId);
// Loads the character, palette and screen files (ids in subtaskDataTable, -1 for none) of BG3 and sends them to VRAM,
// the palette as an extended palette.
void subTask_init_bg3(int charId, int palId, int scrId) {
    BGInfo *bg;
    NNSG2dCharacterData *charData;
    NNSG2dPaletteData *palData;
    NNSG2dScreenData *scrData;
    s32 size;
    void *mem;

    if (charId > -1) {
        bg = &screenResources.bg[3].info;
        bg->charBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(charId));
        size = _get_subtask_data_size(charId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->charBuf, mem, size);
        bg->charBuf = mem;
        NNS_G2dGetUnpackedBGCharacterData(mem, &bg->charChunk);
        charData = bg->charChunk;
        DC_FlushRange(charData->pRawData, charData->szByte);
        charData = bg->charChunk;
        subTaskSendBgChar(3, charData->pRawData, 0, charData->szByte);
    }
    if (palId > -1) {
        bg = &screenResources.bg[3].info;
        bg->palBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(palId));
        size = _get_subtask_data_size(palId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->palBuf, mem, size);
        bg->palBuf = mem;
        DC_FlushRange(mem, size);
        NNS_G2dGetUnpackedPaletteData(bg->palBuf, &bg->palChunk);
        GXS_BeginLoadBGExtPltt();
        palData = bg->palChunk;
        GXS_LoadBGExtPltt(palData->pRawData, 0x6000, palData->szByte);
        GXS_EndLoadBGExtPltt();
    }
    if (scrId > -1) {
        bg = &screenResources.bg[3].info;
        bg->scrBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(scrId));
        size = _get_subtask_data_size(scrId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->scrBuf, mem, size);
        bg->scrBuf = mem;
        NNS_G2dGetUnpackedScreenData(mem, &bg->scrChunk);
        scrData = bg->scrChunk;
        DC_FlushRange(scrData->rawData, scrData->szByte);
        scrData = bg->scrChunk;
        subTaskSendScr(3, scrData->rawData, 0, scrData->szByte);
    }
}

extern "C" void subTask_init_bg2(int charId, int palId, int scrId);
// The same as subTask_init_bg3 for BG2, with a standard BG palette whose first colour is cleared.
void subTask_init_bg2(int charId, int palId, int scrId) {
    BGInfo *bg;
    NNSG2dCharacterData *charData;
    NNSG2dScreenData *scrData;
    s32 size;
    void *mem;

    if (charId > -1) {
        bg = &screenResources.bg[2].info;
        bg->charBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(charId));
        size = _get_subtask_data_size(charId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->charBuf, mem, size);
        bg->charBuf = mem;
        NNS_G2dGetUnpackedBGCharacterData(mem, &bg->charChunk);
        charData = bg->charChunk;
        DC_FlushRange(charData->pRawData, charData->szByte);
        charData = bg->charChunk;
        subTaskSendBgChar(2, charData->pRawData, 0, charData->szByte);
    }
    if (palId > -1) {
        bg = &screenResources.bg[2].info;
        bg->palBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(palId));
        size = _get_subtask_data_size(palId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->palBuf, mem, size);
        bg->palBuf = mem;
        NNS_G2dGetUnpackedPaletteData(bg->palBuf, &bg->palChunk);
        *(u16 *)bg->palChunk->pRawData = 0;
        DC_FlushRange(bg->palChunk->pRawData, 0x200);
        subTaskSendBgPlt(bg->palChunk->pRawData, 0, 0x200);
    }
    if (scrId > -1) {
        bg = &screenResources.bg[2].info;
        bg->scrBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(scrId));
        size = _get_subtask_data_size(scrId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->scrBuf, mem, size);
        bg->scrBuf = mem;
        NNS_G2dGetUnpackedScreenData(mem, &bg->scrChunk);
        scrData = bg->scrChunk;
        DC_FlushRange(scrData->rawData, scrData->szByte);
        scrData = bg->scrChunk;
        subTaskSendScr(2, scrData->rawData, 0, scrData->szByte);
    }
}
