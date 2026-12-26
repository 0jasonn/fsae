#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/window_subinfo_api.h"

// window_subinfo: function TextBox_getClassInfo (0x020b7074), matching.

extern u8 textBoxClassInfo[];

void *TextBox_getClassInfo(void) {
    return textBoxClassInfo;
}
