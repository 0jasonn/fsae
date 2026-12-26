#include "engine/functions.h"
#include "knife/message/knife_message.h"
#include "ui/message.h"

#define REND(m) ((Knife::Message::MessageTextRender *)(m)->renderer)

// Knife_palletChange(msg, value) (0x0204a69c): sets the palette of the text that is drawn next. When the palette group
// changes, the renderer first moves on to the next cell boundary; the attribute cells from there to the end of the row
// take the new palette bits, in both rows of the text line
void Knife_palletChange(KNIFE_MSGSYS *msg, u8 value) {
    Knife::Message::MessageTextRender *renderer;
    s16 count;
    u8 column;
    u8 *cells;

    if ((msg->palletBits & 0x30) != (value & 0x70)) {
        renderer = REND(msg);
        msg->palletBits = value & 0x3f;
        if (renderer->offsetX - msg->isCharDrawn > 0) {
            renderer->offsetX = (renderer->offsetX + 7) & 0xf8;
        }
    } else {
        msg->palletBits = value & 0x3f;
    }
    msg->textColor[0] = value & 0xf;
    column = REND(msg)->offsetX / 8;
    count = 0x1e - column;
    if (msg->openMode == 2) {
        cells = &msg->cellRows[0][column];
    } else {
        cells = &msg->cellRows[msg->lineIndex[0] << 1][column];
    }
    if (count < 0) {
        count = 0;
    }
    value &= 0x30;
    while (count-- != 0) {
        cells[0] = cells[0x1e] = value;
        cells++;
    }
}
