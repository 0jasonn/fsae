#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/window_subinfo_api.h"

// Class information of the TextBox pane.

extern u8 textBoxClassInfo[];

// Returns the class information of TextBox.
void *TextBox_getClassInfo(void) {
    return textBoxClassInfo;
}
