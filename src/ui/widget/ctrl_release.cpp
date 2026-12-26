#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_release_api.h"
#include "ui/widget/ui_element.h"

// ctrl_release: function ManualTocPanel_release (0x020ba80c), provisional name.

extern "C" void UIElement_release(void *self, s32 arg);

// ManualTocPanel_release(self, arg) (0x020ba80c, provisional name): calls the first virtual of subobject A (+0x3c) and
// of subobject B (+0x20) with arg, then UIElement_release(self, arg)
void ManualTocPanel_release(void *selfv, s32 arg) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    ((UIElement *)&self->closedPanel)->release((void *)arg);
    ((UIElement *)&self->openPanel)->release((void *)arg);
    UIElement_release(self, arg);
}
