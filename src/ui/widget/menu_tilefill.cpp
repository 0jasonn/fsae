#include "types.h"
#include "knife/message/tilebuf.h"
#include "ui/widget/menu.h"

// Width and height at the start of a tile map (read signed here)
typedef struct TileMapSize {
    s16 width;
    s16 height;
} TileMapSize;

// MenuList_fillBelowContent(list, view) (0x020be8e8): below the list's last item (at least 0xae lines down) fills the view with copies
// of the list's background tile map, starting at the first row that is still inside the view.
void MenuList_fillBelowContent(MenuList *list, const MenuViewState *view) {
    void *map;
    s16 x;
    s16 bounds[4];
    s16 tileWidth;
    s16 tileHeight;
    s16 pos[2];
    s16 y;

    lobby_copyBounds(bounds, (const s16 *)list->layout);
    y = bounds[3] - bounds[1];
    if (y < 0xae) {
        y = 0xae;
    }
    if (view->fill[3] < y) {
        return;
    }
    map = &list->backgroundMap;
    tileHeight = ((TileMapSize *)list->backgroundMap)->height;
    tileWidth = ((TileMapSize *)list->backgroundMap)->width;
    if (view->fill[1] > y) {
        s16 delta = view->fill[1] - y;
        y = (delta & ~0xf) + y;
    }
    for (; y < view->fill[3]; y += tileHeight) {
        for (x = 0; x < list->viewWidth; x += tileWidth) {
            pos[0] = x;
            pos[1] = y;
            TileBuffer_blitMap((void *)view, pos, (void **)&map);
        }
    }
}
