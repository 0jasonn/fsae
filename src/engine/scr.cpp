#include "engine/functions.h"
#include "engine/scr.h"
#include "game/rankingsave.h"
#include "global.h"
#include "engine/bg_buff.h"

// Scroll and background helpers (module scr).

extern "C" void ScrollFollowTarget(void); // gba code

void scr_init(void);

// Scroll function of each mapState.scrollMode
static const VoidFunc scrollFuncTable[] = {scr_init, ScrollFollowTarget};

// Sets scrollMode 1 and clears mapState.unk_04.
void scr_init(void) {
    mapState.scrollMode = 1;
    mapState.unk_04 = 0;
}

// Runs the scroll function of mapState.scrollMode.
void ScrollMove(void) {
    scrollFuncTable[mapState.scrollMode]();
}

// Returns bgBuffLayer2 when bits 14-15 of the argument are 2 (layer 0x8000), else bgBuffLayer1.
int GetBgBuffAdrs(int a) {
    if (((u32)a >> 14) == 2) {
        return (int)&bgBuffLayer2;
    }
    return (int)&bgBuffLayer1;
}
