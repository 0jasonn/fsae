#include "engine/functions.h"
#include "engine/nns_g2d.h"
#include "knife/subtask/subtask_data.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask_init_bg.h"
#include "engine/screen_globals.h"


// subTask_init_obj(int, int, int, int) (0x0209c41c): switches the sub display control register (0x04001000) to the
// subtask layout, then loads the cell, animation, character and palette files with an id above -1 into
// screenObjInfo and sends the last two to VRAM. Finally it resets the two VRAM proxies.


void subTask_init_obj(int charId, int palId, int cellId, int animId) {
    OBJInfo *info;
    NNSG2dCharacterData *charData;
    NNSG2dPaletteData *palData;
    s32 size;
    void *mem;
    u32 *dispcnt;

    dispcnt = (u32 *)0x04001000;
    *dispcnt = *dispcnt & 0xffcfffef;
    info = &screenObjInfo;
    if (cellId > -1) {
        info->cellBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(cellId));
        size = _get_subtask_data_size(cellId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->cellBuf, mem, size);
        info->cellBuf = mem;
        DC_FlushRange(mem, size);
        NNS_G2dGetUnpackedCellBank(info->cellBuf, &info->cellBank);
    }
    if (animId > -1) {
        info->animBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(animId));
        size = _get_subtask_data_size(animId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->animBuf, mem, size);
        info->animBuf = mem;
        DC_FlushRange(mem, size);
        NNS_G2dGetUnpackedAnimBank(info->animBuf, &info->animBank);
    }
    if (charId > -1) {
        info->charBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(charId));
        size = _get_subtask_data_size(charId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->charBuf, mem, size);
        info->charBuf = mem;
        NNS_G2dGetUnpackedCharacterData(mem, &info->charChunk);
        charData = info->charChunk;
        DC_FlushRange(charData->pRawData, charData->szByte);
        charData = info->charChunk;
        subTaskSendObjChar(charData->pRawData, 0, charData->szByte);
    }
    if (palId > -1) {
        info->palBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(palId));
        size = _get_subtask_data_size(palId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->palBuf, mem, size);
        info->palBuf = mem;
        NNS_G2dGetUnpackedPaletteData(mem, &info->palChunk);
        palData = info->palChunk;
        DC_FlushRange(palData->pRawData, palData->szByte);
        palData = info->palChunk;
        subTaskSendObjPlt(palData->pRawData, 0, palData->szByte);
    }
    NNS_G2dInitImageProxy(&info->image);
    NNS_G2dInitImagePaletteProxy(&info->imagePalette);
}
