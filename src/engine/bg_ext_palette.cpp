#include "global.h"
#include "types.h"
#include "engine/functions.h"
#include "engine/res_player_api.h"
#include "sdk/os/dc_cache.h"
#include "sdk/gx/gx_load.h"

typedef void (*VoidFunc)(void);
typedef void (*LoadFunc)(void *pltt, u32 offset, u32 size);

// BgExtPalette_Load (provisional name): uploads the extended BG palette for the screen with the GX calls of the main or sub
// engine. With a table (count at +0, id list at +4) the palette is split into pieces of 16 or 256 colours (by format) and
// piece i goes to slot ids[i]; without one the whole palette is loaded.
void BgExtPalette_Load(s32 screen, u8 *palette, u8 *table) {
    const NNSG2dPaletteData *pltData;
    const u8 *data;
    VoidFunc begin;
    u32 offset;
    VoidFunc end;
    s32 i;
    u16 id;
    LoadFunc load;
    u32 size;
    s32 count;

    pltData = (const NNSG2dPaletteData *)palette;
    offset = screen << 13;
    DC_FlushRange(pltData->pRawData, pltData->szByte);
    if (screen <= 3) {
        load = GX_LoadBGExtPltt;
        begin = GX_BeginLoadBGExtPltt;
        end = GX_EndLoadBGExtPltt;
    } else {
        offset -= 0x8000;
        begin = GXS_BeginLoadBGExtPltt;
        load = GXS_LoadBGExtPltt;
        end = GXS_EndLoadBGExtPltt;
    }
    if (table != NULL) {
        switch (pltData->fmt) {
        case 3:
            size = 0x20;
            break;
        case 4:
            size = 0x200;
            break;
        default:
            size = 0;
            break;
        }
        count = ((const NNSG2dPaletteCompressInfo *)table)->numPalette;
        for (i = 0; i < count; i++) {
            id = ((const NNSG2dPaletteCompressInfo *)table)->pPlttIdxTable[i];
            data = (const u8 *)pltData->pRawData;
            begin();
            load((void *)(data + size * i), offset + size * id, size);
            end();
        }
    } else {
        begin();
        load(pltData->pRawData, offset, pltData->szByte);
        end();
    }
}
