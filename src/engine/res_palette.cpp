#include "engine/res_player_api.h"
#include "engine/nns_g2d.h"
#include "sdk/gx/gx_load.h"
#include "sdk/os/dc_cache.h"

// Loads the palette of res at offset into texture (target 0), main OBJ (1) or sub OBJ (2) palette memory and fills the
// proxy slot.
extern "C" void NNS_G2dLoadPalette(const NNSG2dPaletteData *res, u32 offset, u32 target, NNSG2dImagePaletteProxy *slot) {
    void *data = res->pRawData;
    u32 size = res->szByte;
    DC_FlushRange(data, size);
    switch (target) {
    case 1:
        if (res->bExtendedPlt) {
            GX_BeginLoadOBJExtPltt();
            GX_LoadOBJExtPltt(data, offset, size);
            GX_EndLoadOBJExtPltt();
        } else {
            GX_LoadOBJPltt(data, offset, size);
        }
        break;
    case 2:
        if (res->bExtendedPlt) {
            GXS_BeginLoadOBJExtPltt();
            GXS_LoadOBJExtPltt(data, offset, size);
            GXS_EndLoadOBJExtPltt();
        } else {
            GXS_LoadOBJPltt(data, offset, size);
        }
        break;
    case 0:
        GX_BeginLoadTexPltt();
        GX_LoadTexPltt(data, offset, size);
        GX_EndLoadTexPltt();
        break;
    }
    slot->fmt = res->fmt;
    slot->bExtendedPlt = res->bExtendedPlt;
    NNS_G2dSetImagePaletteLocation(slot, target, offset);
}
