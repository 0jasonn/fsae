#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_flags.h"
#include "ui/widget/slider_ctrl_api.h"
#include "ui/widget/ui_element.h"

// TODO(headers): declared in ui/widget/menu.h, which this file cannot include (its types clash with the
// ones used here); see the header restructure report.
extern "C" void *Menu_AcquirePoolEntry(void *pool, s32 id, s32 value);

// TODO(headers): this declaration of ManualTocPanel_setGuideShown differs from the shared one;
// see the header restructure report.
extern "C" void ManualTocPanel_setGuideShown(void *self, s32 flag);

// ctrl_flags: functions ManualTocPanel_toggleGuide (0x020bb660), ManualTocPanel_tryToggleGuide (0x020bb698), ManualTocPanel_toggleList (0x020bb6c8) and
// ManualTocPanel_pressCloseButton (0x020bb70c), provisional names. The controller record is the one of slider_ctrl.cpp, with the
// pointers at +0x1c, +0x68 and +0x6c and the flag bytes at +0xac and +0xad.


// ManualTocPanel_toggleGuide(self) (0x020bb660, provisional name): ManualTocPanel_setGuideShown with 1 when flagAc is zero (otherwise 0), then
// Menu_AcquirePoolEntry on the pointer at +0x1c with 2 and 0x80; returns flagAc
extern "C" u8 ManualTocPanel_toggleGuide(ManualTocPanel *self);
u8 ManualTocPanel_toggleGuide(ManualTocPanel *self) {
    ManualTocPanel_setGuideShown(self, (self->isGuideShown == 0) ? 1 : 0);
    Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
    return self->isGuideShown;
}

// ManualTocPanel_tryToggleGuide(self, out) (0x020bb698, provisional name): returns 0 when ManualTocPanel_isMoving (self, out) reports a change,
// otherwise stores the result of ManualTocPanel_toggleGuide at out and returns 1
extern "C" s32 ManualTocPanel_tryToggleGuide(ManualTocPanel *self, u8 *out);
s32 ManualTocPanel_tryToggleGuide(ManualTocPanel *self, u8 *out) {
    if (ManualTocPanel_isMoving(self) != 0) {
        return 0;
    }
    *out = ManualTocPanel_toggleGuide(self);
    return 1;
}

// ManualTocPanel_toggleList(self) (0x020bb6c8, provisional name): ManualTocPanel_setListOpen with 1 when flagAd is zero (otherwise 0),
// the halfword at +0x18 of the pointer at +0x6c set to 10, then Menu_AcquirePoolEntry on the pointer at +0x1c with 8 and 0x80;
// returns flagAd
extern "C" u8 ManualTocPanel_toggleList(ManualTocPanel *self);
u8 ManualTocPanel_toggleList(ManualTocPanel *self) {
    ManualTocPanel_setListOpen((void *)self, (self->isListOpen == 0) ? 1 : 0);
    self->listButton->pressTimer = 10;
    Menu_AcquirePoolEntry(self->soundPool, 8, 0x80);
    return self->isListOpen;
}

// ManualTocPanel_pressCloseButton(self) (0x020bb70c, provisional name): the halfword at +0x18 of the pointer at +0x68 set to 10, then
// Menu_AcquirePoolEntry on the pointer at +0x1c with 4 and 0x80
extern "C" void ManualTocPanel_pressCloseButton(ManualTocPanel *self);
void ManualTocPanel_pressCloseButton(ManualTocPanel *self) {
    self->closeButton->pressTimer = 10;
    Menu_AcquirePoolEntry(self->soundPool, 4, 0x80);
}

// ManualTocPanel_isMoving(self) (0x020bb730, provisional name): 0 when the halfword at +0x26 is in 1..0x95 and the flag is set,
// the halfword at +0x9a equals the one at +4 of the pointer at +0x60 (outside that range) and the two halfwords of the
// slider at +0x5c are equal; otherwise 1
s32 ManualTocPanel_isMoving(void *selfObj) {
    ManualTocPanel *self = (ManualTocPanel *)selfObj;
    s32 result = 1;
    s32 flag = 1;
    s32 inRange = 0;
    s16 pos = self->openPanel.offsetY;

    if (pos > 0) {
        if (pos < 0x96) {
            inRange = 1;
        }
    }
    if (inRange == 0) {
        if (self->sideTargetX == self->subPages->offsetX) {
            flag = 0;
        }
    }
    if (flag == 0) {
        if (self->chapters->scrollY == self->chapters->scrollTargetY) {
            result = 0;
        }
    }
    return result;
}
