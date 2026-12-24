#include "engine/functions.h"
#include "global.h"
#include "game/bg_info.h"

// initObjWithLoadVram (0x020ac6b0): loads the object character data (index1; size1 -1 takes the chunk size) and the
// object palette data (index2; size2 -1 takes the chunk size) and sends them to VRAM
#pragma opt_propagation off
void initObjWithLoadVram(ObjLoadBlock *obj, s32 index1, u32 size1, s32 index2, u32 size2) {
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
        obj->buf1 = buf;
        MIi_CpuCopyFast(getResourceData(id, kind), buf, size);
        ResChunk_OpenRACH(obj->buf1, &obj->chunk1);
        if (size1 == -1) {
            size1 = ((ResChunkRACH *)obj->chunk1)->size;
        }
        DC_FlushRange(((ResChunkRACH *)obj->chunk1)->data, size1);
        subTaskSendObjChar(((ResChunkRACH *)obj->chunk1)->data, 0, size1);
    }
    if (index2 != -1) {
        u32 id; // a local of this block gives the original's registers

        kind = (u8)((u32)index2 >> 31);
        id = (u32)index2 & 0x7fffffff;
        size = getResourceSize(id, kind);
        obj->buf0 = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), obj->buf0, size);
        ResChunk_OpenTTLP(obj->buf0, &obj->chunk0);
        if (length == -1) {
            length = ((ResChunkTTLP *)obj->chunk0)->size;
        }
        DC_FlushRange(((ResChunkTTLP *)obj->chunk0)->data, length);
        subTaskSendObjPlt(((ResChunkTTLP *)obj->chunk0)->data, 0, length);
    }
}
#pragma opt_propagation reset
