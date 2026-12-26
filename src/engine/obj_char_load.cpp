#include "engine/functions.h"
#include "global.h"
#include "engine/nns_g2d.h"
#include "sdk/gx/gx_load.h"
#include "sdk/os/dc_cache.h"

// Size code of a size in characters (1, 2, 4, 8, 16, 32); other sizes give 0.
static inline s32 SizeClass(s32 size) {
    s32 result;

    switch (size) {
    case 1: result = 0; break;
    case 2: result = 1; break;
    case 4: result = 2; break;
    case 8: result = 3; break;
    case 16: result = 4; break;
    case 32: result = 5; break;
    default: result = 0; break;
    }
    return result;
}

#pragma opt_propagation off
// ObjChar_Load (provisional name): loads a character block into texture VRAM or the main or sub OBJ VRAM and fills in
// the record with its size, mapping mode and VRAM offset.
void ObjChar_Load(const NNSG2dCharacterData *data, u32 vramOffset, u32 target, NNSG2dImageProxy *image) {
    u32 mapping = data->mapingType;
    u32 zero = 0;

    if (target != 0) {
        switch (target) {
        case 1:
            *(u32 *)0x04000000 = (*(u32 *)0x04000000 & 0xffcfffef) | mapping;
            break;
        case 2:
            *(u32 *)0x04001000 = (*(u32 *)0x04001000 & 0xffcfffef) | mapping;
            break;
        }
    }
    DC_FlushRange(data->pRawData, data->szByte);
    switch (target) {
    case 0:
        GX_BeginLoadTex();
        GX_LoadTex(data->pRawData, vramOffset, data->szByte);
        GX_EndLoadTex();
        break;
    case 1:
        GX_LoadOBJ(data->pRawData, vramOffset, data->szByte);
        break;
    case 2:
        GXS_LoadOBJ(data->pRawData, vramOffset, data->szByte);
        break;
    }
    if (data->mapingType == 0) {
        s32 sizeS = SizeClass(data->W);
        s32 height = data->H;
        image->attr.sizeS = sizeS;
        image->attr.sizeT = SizeClass(height);
    } else {
        s32 width = data->W;
        s32 height = data->H;
        image->attr.sizeS = width;
        image->attr.sizeT = height;
    }
    {
        u32 unk = data->pixelFmt;
        u32 flag = 1;
        u32 bits = data->mapingType;
        image->attr.fmt = unk;
        image->attr.bExtendedPlt = zero;
        image->attr.plttUse = flag;
        image->attr.mappingType = bits;
    }
    NNS_G2dSetImageLocation(image, target, vramOffset);
}
#pragma opt_propagation reset
