#include "engine/functions.h"
#include "global.h"
#include "knife/message/message_classes.h"
#include "knife/app/knife_app.h"

// Functions in this file (plain names from the debug build, C linkage; the first argument is the TextRenderer):
//   Knife_Message_TextRenderer_onReadNewLine (0x020a5f14)
//   Knife_Message_TextRenderer_onReadPictTag (0x020a5fd4)
//   Knife_Message_TextRenderer_onReadButtonTag (0x020a602c)
//   Knife_Message_TextRenderer_onReadBlankTag (0x020a6084)
//   Knife_Message_TextRenderer_onReadCenterTag (0x020a60b4)
//   Knife_Message_TextRenderer_onReadRightTag (0x020a60e8)
//   Knife_Message_TextRenderer_onReadColorTag (0x020a611c)

extern "C" s32 Knife_Message_TextRenderer_renderPictogram(Knife::Message::TextRenderer *self, s32 pictogramId);
extern "C" void Knife_Message_TextRenderer_onReadPictTag(Knife::Message::TextRenderer *self, s32 pictogram);
extern "C" void Knife_Message_TextRenderer_onReadButtonTag(Knife::Message::TextRenderer *self, s32 button);
extern "C" void Knife_Message_TextRenderer_onReadBlankTag(Knife::Message::TextRenderer *self, s32 width);
extern "C" void Knife_Message_TextRenderer_onReadCenterTag(Knife::Message::TextRenderer *self);
extern "C" void Knife_Message_TextRenderer_onReadRightTag(Knife::Message::TextRenderer *self);
extern "C" void Knife_Message_TextRenderer_onReadColorTag(Knife::Message::TextRenderer *self, s32 color);
extern "C" void Knife_Message_TextRenderer_onReadNewLine(Knife::Message::TextRenderer *self);

// TextRenderer::onReadNewLine() (0x020a5f14): counts a line break while measuring; otherwise it ends the line, takes the
// target's line position and adds the line spacing of the current app settings
void Knife_Message_TextRenderer_onReadNewLine(Knife::Message::TextRenderer *self) {
    if (self->countingLines != 0) {
        self->lineCount++;
        return;
    }
    if (self->measuringWidth != 0) {
        self->measuringWidth = 0;
        return;
    }
    {
        u8 *settings = (u8 *)KnifeApp_getField20Address(KnifeApp_getInstance());

        self->posX = self->target->textStartX;
        self->posY = self->posY + (self->lineSpacing + (*(u8 **)(*(u8 **)settings + 8))[1]);
        self->currentLine = self->currentLine + 1;
    }
}

