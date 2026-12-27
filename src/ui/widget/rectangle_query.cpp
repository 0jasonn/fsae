#include "ui/widget/rectangle_query.h"
// Width of the window frame on each side, from the sizes of its frame textures: one texture serves all sides, four give
// one side each.
extern "C" WindowExtents Window_calcFrameExtents(Pane *self, u8 count, PaneItem *parts) {
    WindowExtents result = {0, 0, 0, 0};
    switch (count) {
    case 1: {
        u16 *size = *(u16 **)parts[0].source;
        s16 y = size[1];
        s16 x = size[0];
        result.top = y;
        result.left = x;
        result.right = x;
        result.bottom = y;
        break;
    }
    case 4:
        result.top = (*(u16 **)parts[0].source)[1];
        result.right = (*(u16 **)parts[1].source)[0];
        result.bottom = (*(u16 **)parts[3].source)[1];
        result.left = (*(u16 **)parts[2].source)[0];
        break;
    }
    return result;
}
