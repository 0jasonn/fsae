#include "engine/functions.h"
#include "global.h"
#include "knife/app/twl.h"

// func_02082c54 (0x02082c54): stores its argument as the callback in data_02171e20 (the callback slot used by
// knifeExitCallback and the ResourceCtrl setup).

// func_02082c54 (0x02082c54)
void func_02082c54(void *fn) {
    GetTwlState().resourceCallback = (void (*)(DISP_CTRL_ *))fn;
}
