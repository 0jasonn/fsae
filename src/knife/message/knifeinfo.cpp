#include "engine/functions.h"
#include "global.h"
#include "knife/message/knifeinfo_api.h"
#include "ui/message.h"

// Functions in this file (original names from the debug build):
//   Knife::Message::KnifeInfoGetter::getVariable(int) const (0x020a1668)

// KnifeInfoGetter::getVariable(int) const (0x020a1668): the variable index (0 to 3) of the message box, or 0 for other
// indexes; the fallback value while there is no message box
s32 Knife_Message_KnifeInfoGetter_getVariable(const void *a, s32 index) {
    const KnifeInfoGetter *self = (const KnifeInfoGetter *)a;
    s32 value = 0;

    if (self->msg != NULL) {
        switch (index) {
        case 0:
            value = self->msg->params[0];
            break;
        case 1:
            value = self->msg->params[1];
            break;
        case 2:
            value = self->msg->params[2];
            break;
        case 3:
            value = self->msg->params[3];
            break;
        }
    } else {
        value = self->fallback;
    }
    return value;
}
