#include "engine/functions.h"
#include "global.h"
#include "knife/app/twl.h"

// SetResourceCallback (0x02082c54): stores its argument as the callback in twlState (the callback slot used by
// knifeExitCallback and the ResourceCtrl setup).

// Stores fn as the callback that ResourceCtrl runs with the latched display state.
void SetResourceCallback(void *fn) {
    GetTwlState().resourceCallback = (void (*)(DISP_CTRL_ *))fn;
}
