#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_c_api.h"

// Class information of the Picture pane.

// Picture_getClassInfo() (0x020b5944, provisional name): vtable slot 0 of Picture
void *Picture_getClassInfo(void) {
    return pictureClassInfo;
}
