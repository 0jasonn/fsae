#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/window_info_api.h"

// Class information of the Window pane.

extern u8 windowClassInfo[];

// Window_getClassInfo() (0x020b64f0, provisional name): vtable slot 0 of Window, returns the class info of Window
void *Window_getClassInfo(void) {
    return windowClassInfo;
}
