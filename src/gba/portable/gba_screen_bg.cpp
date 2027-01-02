#include "engine/bg_buff.h"
#include "engine/bg_map_screen.h"
#include "engine/functions.h"
#include "engine/map_state.h"
#include "engine/vblank.h"

// C++ version of the background part of src/gba/gba_screen.s (0x0208309c and 0x0208365c to 0x02083988) for the portable build: copies the
// visible part of the two map layers into the screen blocks, and changes single cells of a layer. Same behaviour as the assembly,
// not the same bytes.

#define BLOCK_SIZE 32             // rows and columns of a screen block
#define BLOCK_ENTRIES 0x400       // screen entries of a block
#define PAGE_ENTRIES (2 * BLOCK_ENTRIES) // a screen of 64 x 32 entries: two blocks, side by side
#define MAP_COLUMNS 0x80          // entries per row of data_02140fa0 and data_02148fa0

// Copies 32 x 32 entries of the map into one screen block. The rows wrap around in the block, from firstRow on.
// The original copies two entries at a time. With an odd map column its read is not aligned, and then the ARM9 gives the entry itself and
// the one in front of it. This only happens when mapState.offsetX moves the picture by an odd number of entries; it is always 0.
static void copyScreenBlock(u16 *block, u32 firstRow, const u16 *map, u32 mapColumn, u32 mapRow) {
    int second = mapColumn & 1 ? -1 : 1;
    const u16 *src = map + mapRow * MAP_COLUMNS + mapColumn;
    int row;
    int i;

    for (row = 0; row < BLOCK_SIZE; row++) {
        u16 *dst = block + (firstRow + row) % BLOCK_SIZE * BLOCK_SIZE;

        for (i = 0; i < BLOCK_SIZE; i += 2) {
            dst[i] = src[i];
            dst[i + 1] = src[i + second];
        }
        src += MAP_COLUMNS;
    }
}

// Copies the part of a map layer around the scroll position into a screen page. An entry of the map always goes to the same place of the
// page (its column modulo 64, its row modulo 32), so the page does not have to move when the scroll position changes.
static void copyBgScreenWindow(u16 *page, const u16 *map) {
    u32 x = (u16)mapState.scrollX - mapState.originX;
    u32 y = (u16)mapState.scrollY - mapState.originY;
    u32 column = x >> 3;
    u32 row = y >> 3;
    u32 firstColumn = (x + (u16)mapState.offsetX) >> 3 & 63; // place of the upper left corner in the page
    u32 firstRow = (y + (u16)mapState.offsetY) >> 3 & 31;
    u32 left = column - firstColumn % BLOCK_SIZE;

    if (column >= 32 && column < 64) { // the left block is already needed for the columns 64 to 95
        left += BLOCK_SIZE;
    }
    copyScreenBlock(page, firstRow, map, left, row);
    copyScreenBlock(page + BLOCK_ENTRIES, firstRow, map, column + BLOCK_SIZE - firstColumn, row);
}

// Builds the two screen pages of this frame from the maps of both layers, when bgScreenPageDirty asks for it. VBlankIntr sends them to VRAM
// and clears the flag. Called by the scenes after they set the flag (floor_init, multiplay, ending, staff roll).
void UpdateBgScreens(void) {
    if (bgScreenPageDirty[drawBufferIndex] != 0) {
        u16 *pages = (u16 *)bgScreenPages + drawBufferIndex * (2 * PAGE_ENTRIES);

        copyBgScreenWindow(pages, data_02140fa0);
        copyBgScreenWindow(pages + PAGE_ENTRIES, data_02148fa0);
    }
}

static BG_BUFF_ *getLayerMap(u32 layer) {
    return (BG_BUFF_ *)GetBgBuffAdrs(layer);
}

// Sets the collision byte of a cell.
void SetCollisionData(s32 value, u16 cell, u16 layer) {
    getLayerMap(layer)->attr[cell] = value;
}

// Sets the screen entry of a cell in the map. Like the next functions it does not change the picture, RewCellOne does that.
void SetTileIndex(s32 tile, u16 cell, u16 layer) {
    getLayerMap(layer)->screen[cell] = tile;
}

// Screen entry of a cell, with the flip bit.
u16 GetTileIndex(u16 cell, u16 layer) {
    return getLayerMap(layer)->screen[cell];
}

// Gives a cell the screen entry that stands for this kind, so that GetCellKind returns it.
void SetCellKind(u32 kind, u16 cell, u32 layer) {
    BG_BUFF_ *map = getLayerMap(layer);

    map->screen[cell] = map->cellIndex[kind];
}
