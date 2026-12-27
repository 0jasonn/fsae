#include "knife/message/textrender_setup.h"
#include "knife/message/textlength.h"
#include "engine/functions.h"
#include "knife/app/knife_app.h"
#include "global.h"
#include "types.h"
#include "knife/message/knife_message.h"
#include "knife/message/textrender.h"
#include "engine/str_api.h"
#include "engine/codec.h"
#include "ui/widget/ctrl_draw.h"
#include "knife/message/textrender_pict.h"

// TextRender, the renderer that draws a message into a text area: set up from a message screen info, the tag handlers
// (many are empty), the centring values and the canvas clear.

// Knife_Message_TextRender_setupFromMsgScrn (0x020a0f24): sets up the text render from a message screen info: copies its parameters, builds the
// canvas for the text area and draws the first character cells of the window into the screen buffer
void Knife_Message_TextRender_setupFromMsgScrn(KnifeTextRender *self, const TextRenderMsgScrn *info) {
    u32 width = (u32)info->widthPx >> 3;
    u32 height = info->heightCells;
    s32 charInfo;

    NNSG2dFont *font;

    self->lineHeight = 0x10;
    self->offsetY = 0;
    self->colorMapIndex = info->colorMapIndex;
    self->selectCount = 0;
    self->screenBuffer = info->screenBuffer;
    self->palette = info->palette;
    charInfo = info->charInfo;
    NNS_G2dCharCanvasInitForBG(&self->canvas, info->charBase, width, height, 4);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.source = font;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(info->screenBuffer, width, height, 0, 0, 0x20, charInfo & 0x3ff, charInfo >> 12);
    Knife_Message_TextRender_setup(self);
}

// Knife_Message_TextRender_setupCanvas (0x020a0fec): like setupFromMsgScrn, but the text of the message index is
// measured first (the length analyzer provides the centering values)
void Knife_Message_TextRender_setupCanvas(KnifeTextRender *self, const TextRenderMsgScrn *info, s32 index) {
    s32 charInfo = info->charInfo;
    s32 palette = charInfo >> 12;
    s32 first = charInfo & 0x3ff;
    u32 width;
    u32 height;
    NNSG2dFont *font;
    KnifeTextLengthAnalyzer analyzer;

    self->colorMapIndex = info->colorMapIndex;
    self->screenBuffer = info->screenBuffer;
    self->selectCount = 0;
    if (info->centered != 0) {
        Knife_Message_TextRender_setCentered(self, 1);
    } else {
        Knife_Message_TextRender_setCentered(self, 0);
    }
    self->palette = info->palette;
    Knife_Message_TextLengthAnalyzer_TextLengthAnalyzer(&analyzer);
    KnifeApp_MessageRequest(KnifeApp_getInstance(), index, info->appWork, &analyzer, 0);
    Knife_Message_TextRender_setCenteringParam(self, analyzer.lineIndex, analyzer.counts);
    width = (u32)info->widthPx >> 3;
    height = info->heightCells;
    NNS_G2dCharCanvasInitForBG(&self->canvas, info->charBase, width, height, 4);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.source = font;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(info->screenBuffer, width, height, 0, 0, 0x20, first, palette);
    Knife_Message_TextRender_setup(self);
}

// Sets the y offset of the text, used for the start position and added to the icons.
void Knife_Message_TextRender_setOffsetY(KnifeTextRender *self, u8 value) {
    self->offsetY = value;
}

// Sets the number of pixels that a new line moves down.
void Knife_Message_TextRender_setLineHeight(KnifeTextRender *self, u8 value) {
    self->lineHeight = value;
}

// Draws a byte string from the top left of the canvas: converts it to wide characters and lays them out in the writing
// direction of the font. flag is not used.
extern "C" void Knife_Message_TextRender_drawText(KnifeTextRender *self, const char *text, u32 flag) {
    u16 buf[0x100];
    MI_CpuFill(buf, 0, sizeof(buf));
    u32 length = Str_Length((const u8 *)text);
    Codec_BytesToWide(buf, text, length);
    TclLayoutStep step = {0,0};
    TclLayoutDrawer *drawer = &self->drawer;
    TclFontRef *font = (TclFontRef *)drawer->source->data;
    switch (font->info->direction) {
    case 0: case 7: step.dx = 1; break;
    case 1: case 2: step.dy = 1; break;
    case 3: case 4: step.dx = -1; break;
    case 5: case 6: step.dy = -1; break;
    }
    TextCanvas_DrawText(drawer, 0, 0, 1, 0x209, buf, step);
}

// TextRender::setup() (0x020a11fc): resets the centre index and computes the start x from the centring value
void Knife_Message_TextRender_setup(void *a) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->centerIndex = 0;
    self->textDrawn = 0;
    if (self->centered == 0) {
        self->startX = 0;
    } else {
        self->startX = (((s32)self->canvas.width << 3) - self->centering[self->centerIndex]) / 2;
    }
    self->posY = self->offsetY;
}

extern u8 textRenderCanvas_opsTable[]; // table stored at +0x18 of the renderer
extern u8 msgGlyphColorMapIndex[]; // word the plain text stores the flag byte into
extern "C" void Knife_Message_TextRender_onReadPlainText(void *a, const void *text);
// Draws the first character of the run at the current position in the current colour map and advances past it.
void Knife_Message_TextRender_onReadPlainText(void *a, const void *text) {
    KnifeTextRender *self = (KnifeTextRender *)a;
    const Knife::Message::Text *src = (const Knife::Message::Text *)text;
    Knife::Message::Text copy;
    s32 ch;
    NNSG2dFont *font;
    s16 advance;

    copy = *src;
    ch = copy.readFirstCharacter(0);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    self->canvas.operations = (const NNSG2dCharCanvasOps *)textRenderCanvas_opsTable;
    *(u32 *)msgGlyphColorMapIndex = self->colorMapIndex;
    advance = (s16)NNS_G2dCharCanvasDrawChar(&self->canvas, font, self->startX, self->posY, 1, (u16)ch);
    self->textDrawn = 1;
    self->startX = self->startX + advance;
}

// Advance to the next line and recalculate its horizontal starting position.
void Knife_Message_TextRender_onReadNewLine(void *a) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->centerIndex++;
    if (self->centered == 0) {
        self->startX = 0;
    } else {
        self->startX = ((s32)self->canvas.width * 8 - self->centering[self->centerIndex]) / 2;
    }
    self->posY = self->posY + self->lineHeight;
}

// The empty tag handlers have no name in the debug build
void Knife_Message_TextRender_onReadWaitTag(void) {
}

// Empty: the auto advance tag has no effect in TextRender.
void Knife_Message_TextRender_onReadAutoTag(void) {
}

// Empty: the sync tag has no effect in TextRender.
void Knife_Message_TextRender_onReadSyncTag(void) {
}

// Empty: the next page tag has no effect in TextRender.
void Knife_Message_TextRender_onReadNextTag(void) {
}

// TextRender::onReadSelectTag() (0x020a1340): records the position of the next select entry, in cells
void Knife_Message_TextRender_onReadSelectTag(void *a) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->selectTable[self->selectCount * 2] = self->startX / 8;
    self->selectTable[self->selectCount * 2 + 1] = self->posY / 8;
    self->selectCount = self->selectCount + 1;
}

// TextRender::onReadTextSETag() (0x020a1390): an empty tag handler (named after its vtable slot)
void Knife_Message_TextRender_onReadTextSETag(void *a) {
}

// Knife::Message::TextRender::onReadPictTag(Pictogram) (0x020a1394), plain name: draws the icon of the pictogram into the
// canvas at the current position (the icon sheet depends on the game state byte) and moves the position on by 16
void Knife_Message_TextRender_onReadPictTag(KnifeTextRender *self, s32 pictogram) {
    PictogramTable table = textRender_pictogramIconTable;
    u16 packed = table.entry[pictogram];
    u16 cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    BOOL alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    u8 *sheet;

    if (alt) {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x286);
    } else {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1be);
    }
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &self->canvas, self->startX, self->posY + self->offsetY);
    self->startX = self->startX + 0x10;
}

// Knife::Message::TextRender::onReadButtonTag(Button) (0x020a1470), plain name: like the pictogram tag, with the button
// table; buttons 3 and 4 use fixed cells. After the icon the position is rounded to the cell grid and the palette of the
// two cell rows of the icon is set
void Knife_Message_TextRender_onReadButtonTag(KnifeTextRender *self, s32 button) {
    ButtonTable table = textRender_buttonIconTable;
    u16 packed = table.entry[button];
    u16 cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    BOOL alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    u8 *sheet;
    u16 *map;
    s32 row;

    if (alt) {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x286);
    } else {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1be);
    }
    if (button == 3) {
        cell = 0x21;
    }
    if (button == 4) {
        cell = 0x22;
    }
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &self->canvas, self->startX, self->posY + self->offsetY);
    if (self->startX > 0) {
        self->startX = (self->startX + 7) & 0xf8;
    }
    map = (u16 *)(self->screenBuffer + (((self->posY / 8) * 0x20 + self->startX / 8) << 1));
    for (row = 0; row < 2; row++) {
        map[row * 0x20] = (map[row * 0x20] & 0xfff) | (self->palette << 12);
        map[row * 0x20 + 1] = (map[row * 0x20 + 1] & 0xfff) | (self->palette << 12);
    }
    self->startX = self->startX + 0x10;
}

// TextRender::onReadBlankTag(int) (0x020a15e0): moves the start x by the (signed 16-bit) value
void Knife_Message_TextRender_onReadBlankTag(void *a, s32 value) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->startX = self->startX + (s16)value;
}

// TextRender::onReadCenterTag() (0x020a15f4): sets centered to 1
void Knife_Message_TextRender_onReadCenterTag(void *a) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->centered = 1;
}

// Empty: the right alignment tag has no effect in TextRender.
void Knife_Message_TextRender_onReadRightTag(void) {
}

// Empty: the size tag has no effect in TextRender.
void Knife_Message_TextRender_onReadSizeTag(void) {
}

// Empty: the colour tag has no effect in TextRender.
void Knife_Message_TextRender_onReadColorTag(void) {
}

// Empty: TextRender does not draw ruby text.
void Knife_Message_TextRender_onReadRubyBeginTag(void) {
}

// Empty: TextRender does not draw ruby text.
void Knife_Message_TextRender_onReadRubyEndTag(void) {
}

// TextRender::setCenteringParam(long, unsigned short const*) (0x020a1614): copies count centring values
void Knife_Message_TextRender_setCenteringParam(void *a, s32 count, const u16 *values) {
    KnifeTextRender *self = (KnifeTextRender *)a;
    s32 i;

    for (i = 0; i < count; i++) {
        self->centering[i] = values[i];
    }
}

// TextRender::setCentered (0x020a1644, name invented): sets centered
void Knife_Message_TextRender_setCentered(void *a, u8 value) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->centered = value;
}

// TextRender::clearCanvas(int) (0x020a164c): clears the canvas with the low four bits of mode
void Knife_Message_TextRender_clearCanvas(void *a, s32 mode) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->canvas.operations->clear(&self->canvas, mode & 0xf);
}
