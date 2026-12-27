#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"
#include "ui/widget/menu.h"

// Functions in this file (provisional name):
//   Page_getBounds (0x020b52f8)

// Page_getBounds(dst, src) (0x020b52f8, provisional name): sets dst to (0, 0, width, height) of the page src
void Page_getBounds(s16 *dst, const NTPGLayout *src) {
    s16 w;
    s16 h;

    h = src->height;
    w = src->width;
    dst[0] = 0;
    dst[1] = 0;
    dst[2] = w;
    dst[3] = h;
}
