#include "engine/functions.h"
#include "global.h"
#include "engine/obj_char_load.h"
#include "engine/slots_api.h"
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
// The name ObjChar_Load is provisional.
void ObjChar_Load(void *dataBlock, s32 vramOffset, s32 target, s32 *entryBlock) {
    ObjCharData *data = (ObjCharData *)dataBlock;
    ObjCharEntry *entry = (ObjCharEntry *)entryBlock;
    u32 mapping = data->mappingBits;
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
    DC_FlushRange(data->data, data->size);
    switch (target) {
    case 0:
        GX_BeginLoadTex();
        GX_LoadTex(data->data, vramOffset, data->size);
        GX_EndLoadTex();
        break;
    case 1:
        GX_LoadOBJ(data->data, vramOffset, data->size);
        break;
    case 2:
        GXS_LoadOBJ(data->data, vramOffset, data->size);
        break;
    }
    if (data->mappingBits == 0) {
        s32 h = SizeClass(data->heightPx);
        s32 w = data->widthPx;
        entry->sizeClassHeight = h;
        entry->sizeClassWidth = SizeClass(w);
    } else {
        s32 h = data->heightPx;
        s32 w = data->widthPx;
        entry->sizeClassHeight = h;
        entry->sizeClassWidth = w;
    }
    {
        u32 unk = data->pixelFmt;
        u32 flag = 1;
        u32 bits = data->mappingBits;
        entry->fmt = unk;
        entry->bExtendedPlt = zero;
        entry->loaded = flag;
        entry->mappingBits = bits;
    }
    Slots_Set(entry->slots, target, vramOffset);
}
#pragma opt_propagation reset
