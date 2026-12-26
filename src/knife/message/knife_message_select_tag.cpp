#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"

// Functions in this file (original name from the debug build):
//   MessageTextRender::onReadSelectTag (0x020a089c)

// The select-tag state (0x0217d350, +4 is read as msgGlyphColorMapIndex elsewhere) and the choice block of the message box
// (0x0217d358). They are defined here: the ROM addresses them through one base register and has two literal pool
// entries for msgSelectState.
u8 msgSelectState[8];
u8 msgChoiceBlock[0x14];

namespace Knife {
namespace Message {

// MessageTextRender::onReadSelectTag() (0x020a089c): clears the choice state once and marks a choice as pending
void MessageTextRender::onReadSelectTag(void) {
    if (msgSelectState[0] == 1) {
        return;
    }
    MIi_CpuClearFast(0, msgSelectState, 4);
    MIi_CpuClearFast(0, msgChoiceBlock, 0x14);
    msgSelectState[0] = 1;
    msgChoiceBlock[0] = 1;
}

}
}
