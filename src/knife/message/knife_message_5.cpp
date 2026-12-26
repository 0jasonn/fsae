#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"
#include "types.h"
#include "knife/message/knife_message_layout.h"
#include "ui/message.h"

// Functions in this file (original names from the debug build):
//   MessageTextRender::onReadBlankTag (0x020a0dac)

namespace Knife {
namespace Message {

// MessageTextRender::onReadBlankTag(int) (0x020a0dac): moves the text x position by a blank of value pixels
void MessageTextRender::onReadBlankTag(int value) {
    offsetX = offsetX + (s16)value;
}

}
}

// Unnamed stubs (owner not identified): empty slots or a single store, dsd names kept.

void Knife_Message_MessageTextRender_onReadCenterTag(void) {
}

void Knife_Message_MessageTextRender_onReadRightTag(void) {
}

void Knife_Message_MessageTextRender_onReadSizeTag(void) {
}

// Functions in this file (original names from the debug build):
//   Knife::Message::MessageTextRender::onReadColorTag (0x020a0dcc). changePalette (0x020a0dfc) follows in message_change_palette.cpp.
// The method is not declared in knife/message/knife_message.h yet, so it is written with C linkage taking the object first.

using Knife::Message::MessageTextRender;

// MessageTextRender::onReadColorTag(ColorType) (0x020a0dcc): clears the colour reset flag and sets the palette of the
// colour given by the two tables
extern "C" void Knife_Message_MessageTextRender_onReadColorTag(MessageTextRender *self, s32 colorType);
void Knife_Message_MessageTextRender_onReadColorTag(MessageTextRender *self, s32 colorType) {
    u8 index;
    u8 palette;

    index = msgColorTypeIndexTable[colorType];
    palette = msgColorPaletteTable[index];
    self->sceneInfo->savedPalette = 0;
    Knife_Message_MessageTextRender_changePalette(self, palette);
}
