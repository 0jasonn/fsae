#include "engine/functions.h"
#include "engine/palette_buff.h"
#include "game/dispctrl_api.h"
#include "global.h"
#include "types.h"
#include "engine/objwork.h"

// Functions in this file (module disp, original names from the debug build):
//   DispCtrlClear (DispCtrlClear()), AssignObj (AssignObj(void*))

#include "engine/display_state.h"

// DispCtrlClear (0x0202a700): clears the display block displayStatePtr points to and sets its displayFlags to 0x40.
void DispCtrlClear(void) {
    MemClearFast(displayStatePtr, sizeof(DisplayState));
    displayStatePtr->displayFlags = 0x40;
}

// AssignObj (0x0202a728): 1 when the pointer lies in the object range objWorkPool .. &vblankCopyCount, otherwise 0.
int AssignObj(void *ptr) {
    if ((u8 *)ptr >= objWorkPool && (u8 *)ptr < &vblankCopyCount) {
        return 1;
    }
    return 0;
}
