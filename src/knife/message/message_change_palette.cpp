#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"
#include "knife/message/knife_message_layout.h"
#include "ui/message.h"
using Knife::Message::MessageTextRender;

// MessageTextRender::changePalette (0x020a0dfc): sets the palette bits of the scene; a change of the upper bits moves the pen
// to the next cell. The rest of the row (two cell rows) gets the new palette.
void Knife_Message_MessageTextRender_changePalette(MessageTextRender *self, u8 palette) {
    u8 cellPalette;
    KNIFE_MSGSYS *msg;
    u8 *base;
    s16 count;
    u8 *cell;
    u8 column;

    if ((self->sceneInfo->palletBits & 0x30) != (palette & 0x70)) {
        self->sceneInfo->palletBits = palette & 0x3f;
        if (self->offsetX - self->sceneInfo->isCharDrawn > 0) {
            self->offsetX = (self->offsetX + 7) & 0xf8;
        }
    } else {
        self->sceneInfo->palletBits = palette & 0x3f;
    }
    self->sceneInfo->textColor = palette & 0x0f;
    column = self->offsetX / 8;
    count = 0x1e - column;
    msg = self->sceneInfo;
    if (msg->openMode == 2) {
        base = msg->cellRows[0];
    } else {
        base = msg->cellRows[msg->lineIndex << 1];
    }
    cell = base + column;
    if (count < 0) {
        count = 0;
    }
    if (count-- != 0) {
        cellPalette = palette & 0x30;
        do {
            cell[0] = cell[0x1e] = cellPalette;
            cell++;
        } while (count-- != 0);
    }
}
