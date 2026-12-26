#include "engine/functions.h"
#include "game/triangle.h"
#include "engine/display_state.h"


// MakeCircleWindow (0x0202b620): builds the circle window: traces the circle with the midpoint algorithm into
// triangleTable (the radius of every scanline), spreads it into the span bank and stores the first span word in the
// display shadow.
void MakeCircleWindow(s16 centerX, s16 centerY, s16 radius) {
    s16 x;
    s16 y;
    s16 decision;
    s16 *table = triangleTable;

    MemClearFast(circleSpanBanks + drawBufferIndex * 0x180, 0x140);
    decision = 3 - radius * 2;
    y = radius;
    x = 0;
    if (radius >= 0) {
        do {
            table[x] = y;
            table[y] = x;
            if (decision < 0) {
                decision = decision + (s16)(x * 4 + 6);
                x++;
            } else {
                decision = decision + (s16)((x - y) * 4 + 10);
                y--;
                x++;
            }
        } while (y >= x);
    }
    make_circle_data(centerX, centerY, radius);
    displayState.win0H = *(u16 *)(circleSpanBanks + drawBufferIndex * 0x180);
}
