#include "engine/functions.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/tilebuf.h"

// TileBuffer_fillRect (0x020b73b8): clips the rectangle at pos (size from size) to the bounds of self (self+8)
// and writes value into every tile of the clipped area.
void TileBuffer_fillRect(void *self, s16 *pos, s16 *size, u16 value) {
    Rect clip;
    Point posCopy;
    Point sizeCopy;
    s32 row;
    s32 col;
    u16 *rowData;
    s16 width;

    sizeCopy.x = size[0];
    sizeCopy.y = size[1];
    posCopy.x = pos[0];
    posCopy.y = pos[1];
    ClipRectToBounds(&clip, &posCopy, &sizeCopy, (const Rect *)((u8 *)self + 8));
    width = clip.right - clip.left;
    if (width != 0) {
        for (row = clip.top; row < clip.bottom; row++) {
            rowData = TileBuffer_getRow(self, (s16)(pos[1] + row));
            for (col = clip.left; col < clip.right; col++) {
                rowData[pos[0] + col] = value;
            }
        }
    }
}
