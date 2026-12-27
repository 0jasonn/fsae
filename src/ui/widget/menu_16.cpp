#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Forwarder to SndCapture_EndSleep (role not confirmed).
void SndSys_PostSleepCallback(s32 a, s32 b, s32 c, s32 d) {
    SndCapture_EndSleep(a, b, c, d);
}
