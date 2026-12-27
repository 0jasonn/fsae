#include "engine/functions.h"
#include "global.h"
#include "knife/message/message_classes.h"
#include "knife/message/rendertarget_api.h"

// Functions in this file (original names from the debug build):
//   RenderTarget::finalize() (0x020a4e8c)
// Plain (extern "C") because rendertarget.cpp calls it by its plain name.

// RenderTarget::finalize() (0x020a4e8c): if the target is in use, clears its state block and the use flag
void Knife_Message_RenderTarget_finalize(void *self) {
    Knife::Message::RenderTarget *target = (Knife::Message::RenderTarget *)self;

    if (target->initialized == 0) {
        return;
    }
    target->charBase = NULL;
    target->oamBase = NULL;
    target->mode = 0;
    target->charOffset = 0;
    target->cellX = 0;
    target->cellY = 0;
    target->widthCells = 0;
    target->heightCells = 0;
    target->objPriority = 0;
    target->firstOamIndex = 0;
    target->color256 = 0;
    target->extra = 0;
    target->pictogramOffsetX = 0;
    target->pictogramOffsetY = 0;
    target->pictogramPriority = 0;
    target->initialized = 0;
}

// Functions in this file (original names from the debug build):
//   RenderTarget::getNumberOfUsingOBJ() const (0x020a4ee0)

namespace Knife {
namespace Message {

// RenderTarget::getNumberOfUsingOBJ() const (0x020a4ee0): the OBJ count of the target, for modes whose last digit is 4
// (anything else terminates the program)
s32 RenderTarget::getNumberOfUsingOBJ(void) const {
    if (mode % 10 == 4) {
        return CharCanvas_CalcObjCount(widthCells, heightCells);
    }
    OS_Terminate();
    return 0;
}

}
}
