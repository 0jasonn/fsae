#include "global.h"
#include "types.h"
#include "sdk/pm/pm.h"

// PMi_RunCallback(result) (0x0201c854): clears the busy flag, then takes the callback (if any), clears it and calls it with
// result and the stored argument.
void PMi_RunCallback(u32 result) {
    PMiCallback callback;
    u32 arg;

    arg = PMi_Work.callbackArg;
    callback = PMi_Work.callback;
    PMi_Work.busy = 0;
    if (callback == NULL) {
        return;
    }
    PMi_Work.callback = NULL;
    callback(result, arg);
}
