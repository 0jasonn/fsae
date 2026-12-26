#include "engine/functions.h"
#include "global.h"
#include "game/bg_info.h"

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
