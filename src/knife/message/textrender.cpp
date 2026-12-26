#include "engine/functions.h"
#include "global.h"
#include "knife/message/textrender.h"
#include "knife/app/knife_app.h"

// Functions in this file (original names from the debug build):
//   TextRender::setup() (0x020a11fc)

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

// Functions in this file (original names from the debug build):
//   TextRender::onReadPlainText(Text const*) (0x020a1244)

extern u8 textRenderCanvas_opsTable[]; // table stored at +0x18 of the renderer
extern u8 msgGlyphColorMapIndex[]; // word the plain text stores the flag byte into
// Copy of a Knife::Message::Text (three words)
typedef struct KnifeMsgTextPlain {
    u32 a;
    u32 b;
    u32 c;
} KnifeMsgTextPlain;

extern "C" void Knife_Message_TextRender_onReadPlainText(void *a, const void *text);
void Knife_Message_TextRender_onReadPlainText(void *a, const void *text) {
    KnifeTextRender *self = (KnifeTextRender *)a;
    const KnifeMsgTextPlain *src = (const KnifeMsgTextPlain *)text;
    KnifeMsgTextPlain copy;
    s32 ch;
    void *field;
    s16 advance;

    copy.a = src->a;
    copy.b = src->b;
    copy.c = src->c;
    ch = ((const Knife::Message::Text *)&copy)->readFirstCharacter(0);
    field = KnifeApp_getField20Address(KnifeApp_getInstance());
    self->canvas.operations = (const NNSG2dCharCanvasOps *)textRenderCanvas_opsTable;
    *(u32 *)msgGlyphColorMapIndex = self->colorMapIndex;
    advance = (s16)NNS_G2dCharCanvasDrawChar(&self->canvas, field, self->startX, self->posY, 1, (u16)ch);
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
