#include "engine/functions.h"
#include "knife/app/twl.h"

// Exit callback registered by twlInit: unless the manual flag is set, switches the hardware off
// and raises the exit flag.
void knifeExitCallback(void *arg) {
    if (Knife_GetManualFlag() == 0) {
        func_0218a860(0);
        data_02171e20[1] = 1;
    }
}
