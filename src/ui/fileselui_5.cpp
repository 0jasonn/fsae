#include "engine/functions.h"
#include "global.h"
#include "ui/widget/uiobject.h"
#include "ui/fileselui.h"

// Functions in this file (plain names from the debug build, C linkage):
//   fileSelUIView_moveOut_wait (0x020a8178)


// fileSelUIView::moveOut_wait() (0x020a8178): true once the first UI object has finished its move (ratio 0x1000)
BOOL fileSelUIView_moveOut_wait(void *self) {
    return UIObject_getDurationRatio(fileSelUIObjects) == 0x1000;
}
