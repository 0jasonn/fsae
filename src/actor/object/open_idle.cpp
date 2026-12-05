#include "engine/functions.h"
#include "global.h"
#include "actor/object/option.h"

// open_idle, 0x0205c08c: waits for the panel request (bit 7 of the panel state), takes the slot from its low bits and
// either closes the panel layers (slot 3) or sets up the window register values of the slot and starts opening.
void open_idle(Entity *e) {
    u8 state = effectState.panelState;
    u8 slot;
    u16 windowRows;
    u8 height;
    if (!(state & 0x80)) {
        return;
    }
    slot = state & 3;
    e->type2 = slot;
    effectState.panelState = slot | 0x40;
    effectState.panelShown = 1;
    if (slot >= 3) {
        displayState.displayFlags &= 0xf9ff;
        return;
    }
    displayState.displayFlags |= 0x2600;
    displayState.winIn = 0x3f;
    displayState.winOut = 0x1f39;
    displayState.win0H = 0xf0;
    windowRows = win_open_table[slot];
    displayState.win0V = windowRows;
    height = windowRows;
    displayState.bg[2].scrollY = -height;
    displayState.bg[1].scrollY = displayState.bg[2].scrollY;
    e->timer = height;
    e->subtimer = 0;
    e->action++;
    SoundReq(0x43);
}
