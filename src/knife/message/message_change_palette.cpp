#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"
#include "knife/message/knife_message_layout.h"
using Knife::Message::MessageTextRender;

#define SCENE(self) ((KnifeMsgSceneLayout *)(self)->sceneInfo)

// MessageTextRender::changePalette (0x020a0dfc): sets the palette bits of the scene; a change of the upper bits moves the pen
// to the next cell. The rest of the row (two cell rows) gets the new palette.
void Knife_Message_MessageTextRender_changePalette(MessageTextRender *self, u8 palette) {
    u8 cellPalette;
    KnifeMsgSceneLayout *layout;
    u8 *base;
    s16 count;
    u8 *cell;
    u8 column;

    if ((SCENE(self)->paletteFlags & 0x30) != (palette & 0x70)) {
        SCENE(self)->paletteFlags = palette & 0x3f;
        if (self->offsetX - SCENE(self)->indent > 0) {
            self->offsetX = (self->offsetX + 7) & 0xf8;
        }
    } else {
        SCENE(self)->paletteFlags = palette & 0x3f;
    }
    SCENE(self)->palette2b = palette & 0x0f;
    column = self->offsetX / 8;
    count = 0x1e - column;
    layout = SCENE(self);
    if (layout->mode25 == 2) {
        base = layout->cellTable;
    } else {
        base = &layout->cellTable[(layout->rowStep << 1) * 0x1e];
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
