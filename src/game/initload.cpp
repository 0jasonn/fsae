#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask_data.h"
#include "game/bg_info.h"

// Loading of the subtask resources into the BG and OBJ structures (module initload).

// The subtask data helpers (C++ linkage)
s32 _get_subtask_data_lang(s32 index);
s32 _get_subtask_data_size_lang(s32 index);

// getResourceData(unsigned long, unsigned char) (0x020ac3d0): pointer to the entry in the table
extern "C" void *getResourceData(u32 id, u8 lang);
void *getResourceData(u32 id, u8 lang) {
    if (lang != 0) {
        return (u8 *)subtaskLangData + _get_subtask_data_lang(id);
    }
    return (u8 *)subtaskDataTable + _get_subtask_data(id);
}

// getResourceSize(unsigned long, unsigned char) (0x020ac40c): size of the entry, language table when lang is set
extern "C" u32 getResourceSize(u32 id, u8 lang);
u32 getResourceSize(u32 id, u8 lang) {
    if (lang != 0) {
        return _get_subtask_data_size_lang(id);
    }
    return _get_subtask_data_size(id);
}

// initBgWithLoadVram (0x020ac428): loads the character (through initBgCharWithLoadVram), palette and screen data of
// a BG layer. flags bit 1 frees the palette buffer, bit 2 the screen buffer (bit 1 of the character load frees the character).
void initBgWithLoadVram(BGInfo *bg, u32 layer, s32 charIndex, s32 palIndex, s32 scrIndex, u32 flags) {
    if (charIndex != -1) {
        initBgCharWithLoadVram(bg, layer, charIndex, 0, flags);
    }
    if (palIndex != -1) {
        u8 kind;
        u32 id;
        u32 size;

        kind = (u8)((u32)palIndex >> 31);
        id = (u32)palIndex & 0x7fffffff;
        size = getResourceSize(id, kind);
        bg->palBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), bg->palBuf, size);
        NNS_G2dGetUnpackedPaletteData(bg->palBuf, &bg->palChunk);
        DC_FlushRange(bg->palChunk->pRawData, bg->palChunk->szByte);
        subTaskSendBgPlt(bg->palChunk->pRawData, 0, bg->palChunk->szByte);
        if ((flags & 2) != 0) {
            GlobalFree(bg->palBuf);
            bg->palBuf = 0;
            bg->palChunk = 0;
        }
    }
    if (scrIndex != -1) {
        u32 id;
        u8 kind;
        u32 size;
        void *buf;

        kind = (u8)((u32)scrIndex >> 31);
        id = (u32)scrIndex & 0x7fffffff;
        size = getResourceSize(id, kind);
        buf = EL_GetGlobalAdr(size, 0x20);
        bg->scrBuf = buf;
        MIi_CpuCopyFast(getResourceData(id, kind), buf, size);
        NNS_G2dGetUnpackedScreenData(bg->scrBuf, &bg->scrChunk);
        DC_FlushRange((u8 *)bg->scrChunk->rawData, bg->scrChunk->szByte);
        subTaskSendBgChar((s16)layer, (u8 *)bg->scrChunk->rawData, 0, bg->scrChunk->szByte);
        if ((flags & 4) != 0) {
            GlobalFree(bg->scrBuf);
            bg->scrBuf = 0;
            bg->scrChunk = 0;
        }
    }
}

// initBgCharWithLoadVram (0x020ac594): loads character data of a resource, sends it to VRAM, optionally frees it
void initBgCharWithLoadVram(BGInfo *bg, u32 layer, s32 index, u32 offset, u32 freeFlag) {
    u32 size;
    void *buf;
    void *data;
    u8 kind;
    u32 id;

    if (index == -1) {
        return;
    }
    kind = (u8)((u32)index >> 31);
    id = (u32)index & 0x7fffffff;
    size = getResourceSize(id, kind);
    buf = EL_GetGlobalAdr(size, 0x20);
    bg->charBuf = buf;
    data = getResourceData(id, kind);
    MIi_CpuCopyFast(data, buf, size);
    NNS_G2dGetUnpackedBGCharacterData(bg->charBuf, &bg->charChunk);
    DC_FlushRange(bg->charChunk->pRawData, bg->charChunk->szByte);
    subTaskSendBgChar((s16)layer, bg->charChunk->pRawData, offset, bg->charChunk->szByte);
    if ((freeFlag & 1) == 0) {
        return;
    }
    GlobalFree(bg->charBuf);
    bg->charBuf = 0;
    bg->charChunk = 0;
}

// initScrWithLoad (0x020ac64c): copies a screen resource into a new 0x20-aligned buffer and reads its chunk
void initScrWithLoad(BGInfo *bg, u32 unused, s32 index) {
    u32 size;
    void *buf;
    void *data;
    u8 kind;
    u32 id;

    if (index == -1) {
        return;
    }
    kind = (u8)((u32)index >> 31);
    id = (u32)index & 0x7fffffff;
    size = getResourceSize(id, kind);
    buf = EL_GetGlobalAdr(size, 0x20);
    bg->scrBuf = buf;
    data = getResourceData(id, kind);
    MIi_CpuCopyFast(data, buf, size);
    NNS_G2dGetUnpackedScreenData(bg->scrBuf, &bg->scrChunk);
}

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

// initCellAnimation (0x020ac7dc): loads the cell data of two resources. index1 takes a 16-bit id, index2 a 31-bit id;
// the top bit of each selects the second resource table. -1 skips a resource.
void initCellAnimation(OBJInfo *obj, s32 index1, s32 index2) {
    if (index1 != -1) {
        u32 size;
        u8 kind;
        u32 id;

        kind = (u8)((u32)index1 >> 31);
        id = (u16)index1;
        size = getResourceSize(id, kind);
        obj->cellBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), obj->cellBuf, size);
        NNS_G2dGetUnpackedCellBank(obj->cellBuf, &obj->cellBank);
    }
    if (index2 == -1) {
        return;
    }
    {
        u32 size;
        u32 id;
        u8 kind;

        kind = (u8)((u32)index2 >> 31);
        id = (u32)index2 & 0x7fffffff;
        size = getResourceSize(id, kind);
        obj->animBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), obj->animBuf, size);
        NNS_G2dGetUnpackedAnimBank(obj->animBuf, &obj->animBank);
    }
}
