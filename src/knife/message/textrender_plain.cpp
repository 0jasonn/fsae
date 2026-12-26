#include "engine/functions.h"
#include "global.h"
#include "knife/message/message_classes.h"
#include "knife/message/text_tokenizer.h"
#include "knife/app/knife_app.h"
#include "knife/message/textrender_width.h"

// Functions in this file (plain names from the debug build, C linkage; the first argument is the TextRenderer):
//   Knife_Message_TextRenderer_onReadPlainText (0x020a5e28)

// TextRenderer::onReadPlainText(Text const*) (0x020a5e28): when the text is only measured (measuringWidth) the width is added to
// lineWidth, otherwise every character is drawn at posX and the position advances by its width plus the spacing
extern "C" void Knife_Message_TextRenderer_onReadPlainText(Knife::Message::TextRenderer *self,
                                                           const Knife::Message::Text *text) {
    Knife::Message::Text copy;
    void *app;
    u32 ch;

    if (self->countingLines != 0) {
        return;
    }
    if (self->measuringWidth != 0) {
        self->lineWidth += Knife_Message_TextRenderer_calcTextWidth(self, text);
        return;
    }
    app = KnifeApp_getField20Address(KnifeApp_getInstance());
    copy = *text;
    ch = copy.readFirstCharacterAndStep(0);
    if (ch == 0) {
        return;
    }
    do {
        u8 *slot = (u8 *)self->target + self->colorIndex;
        s32 width = NNS_G2dCharCanvasDrawChar((u8 *)self->target + 4, app, self->posX, self->posY, slot[0x60], (u16)ch);
        self->posX += width + self->charSpacing;
        ch = copy.readFirstCharacterAndStep(0);
    } while (ch != 0);
}
