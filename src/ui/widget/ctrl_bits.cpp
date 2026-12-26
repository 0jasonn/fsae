#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_flags.h"

// ctrl_bits: function ManualTocPanel_enablePrevNext (0x020bb1bc), provisional name.

// ManualTocPanel_enablePrevNext(self, a, b) (0x020bb1bc, provisional name): bit 1 of the flags of child A is set when a is zero,
// and bit 1 of the flags of child B is set when b is zero (the other bits are kept)
void ManualTocPanel_enablePrevNext(ManualTocPanel *self, s32 a, s32 b) {
    ManualButton *child;

    child = self->prevButton;
    child->bits.disabled = (a == 0);
    child = self->nextButton;
    child->bits.disabled = (b == 0);
}
