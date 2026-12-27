#include "engine/functions.h"
#include "global.h"
#include "knife/message/message_classes.h"
#include "knife/message/text_tokenizer.h"
#include "knife/app/knife_app.h"
#include "knife/message/textrender_width.h"
#include "knife/message/text_box_api.h"

// Functions in this file (plain names from the debug build, C linkage; the first argument is the TextRenderer):
//   Knife_Message_TextRenderer_calcTextWidth (0x020a54bc)

// TextRenderer::calcTextWidth(Text const*) const (0x020a54bc): the width of the text in pixels, the advance of every
// character plus the spacing of the renderer (charSpacing)
extern "C" s32 Knife_Message_TextRenderer_calcTextWidth(const Knife::Message::TextRenderer *self,
                                                        const Knife::Message::Text *text) {
    NNSG2dFont *font;
    Knife::Message::Text copy;
    u32 ch;
    s32 width;
    u32 index;
    NNSG2dGlyphWidth *glyph;

    font = KnifeApp_getFont(KnifeApp_getInstance());
    copy = *text;
    width = 0;
    ch = copy.readFirstCharacterAndStep(0);
    while (ch != 0) {
        index = NNS_G2dFontFindGlyphIndex(font, (u16)ch);
        if (index == 0xffff) {
            index = font->data->defaultGlyph;
        }
        glyph = NNS_G2dFontGetCharWidthsFromIndex(font, index);
        s32 step = width + glyph->advance;
        width = step + self->charSpacing;
        ch = copy.readFirstCharacterAndStep(0);
    }
    return width;
}
