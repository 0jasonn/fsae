#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/menu.h"

// ctrl_leaf: functions ResPlayerPool_release (0x020bc1fc), Ctrl_lookupEntry (0x020bc51c), ManualTocPanel_getPageHeight (0x020bc574) and
// ResPlayerPool_getPlayer (0x020bc260), provisional names. Each function is in its own unit (the addresses are not contiguous).

s32 ManualTocPanel_getPageHeight(void *obj) {
    ManualTocPanel *self = (ManualTocPanel *)obj;

    s32 value = 0x94;
    if (self->isListOpen != 0) {
        value = 0;
    }
    return value;
}
