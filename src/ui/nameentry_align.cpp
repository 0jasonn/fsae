#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/nameentry_align.h"
#include "knife/app/knife_app.h"
#include "knife/message/text_box_api.h"
#include "knife/message/rendertarget.h"

// nameentry_align: function nameEntryUIView_alignCenter (0x020ae7a8).

// nameEntryUIView::alignCenter(index, width) (0x020ae7a8): centres the render target of the entry index horizontally in
// width, using the first two bytes of the text range entry found for the entry's text id (the first is the left offset
// and the second the width)
void nameEntryUIView_alignCenter(void *self, s32 index, s32 width) {
    u16 textId;
    Knife::Message::RenderTarget *target;
    NNSG2dFont *font;
    u32 range;
    NNSG2dGlyphWidth *entry;
    s16 savedY;

    textId = nameEntryUIView_getTextFromIndex(self, index);
    target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(index);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    range = NNS_G2dFontFindGlyphIndex(font, textId);
    if (range == 0xffff) {
        range = font->data->defaultGlyph;
    }
    entry = NNS_G2dFontGetCharWidthsFromIndex(font, range);
    savedY = target->textStartY;
    target->textStartX = -entry->bearing + (width - entry->width) / 2;
    target->textStartY = savedY;
}
