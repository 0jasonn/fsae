#include "engine/functions.h"
#include "global.h"
#include "game/bg_info.h"

// initObjWithLoadVram (0x020ac6b0): loads the object character data (index1; size1 -1 takes the chunk size) and the
// object palette data (index2; size2 -1 takes the chunk size) and sends them to VRAM
#pragma opt_propagation off
void initObjWithLoadVram(OBJInfo *obj, s32 index1, u32 size1, s32 index2, u32 size2) {
    u32 size;
    u8 kind;
    u32 id;
    void *buf;
    u32 length = size2;

    if (index1 != -1) {
        kind = (u8)((u32)index1 >> 31);
        id = (u32)index1 & 0x7fffffff;
        size = getResourceSize(id, kind);
        buf = EL_GetGlobalAdr(size, 0x20);
        obj->charBuf = buf;
        MIi_CpuCopyFast(getResourceData(id, kind), buf, size);
        NNS_G2dGetUnpackedCharacterData(obj->charBuf, &obj->charChunk);
        if (size1 == -1) {
            size1 = obj->charChunk->szByte;
        }
        DC_FlushRange(obj->charChunk->pRawData, size1);
        subTaskSendObjChar(obj->charChunk->pRawData, 0, size1);
    }
    if (index2 != -1) {
        u32 id; // a local of this block gives the original's registers

        kind = (u8)((u32)index2 >> 31);
        id = (u32)index2 & 0x7fffffff;
        size = getResourceSize(id, kind);
        obj->palBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), obj->palBuf, size);
        NNS_G2dGetUnpackedPaletteData(obj->palBuf, &obj->palChunk);
        if (length == -1) {
            length = obj->palChunk->szByte;
        }
        DC_FlushRange(obj->palChunk->pRawData, length);
        subTaskSendObjPlt(obj->palChunk->pRawData, 0, length);
    }
}
#pragma opt_propagation reset
