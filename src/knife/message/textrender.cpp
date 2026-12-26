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
        self->startX = ((self->widthCells << 3) - self->centering[self->centerIndex]) / 2;
    }
    self->posY = self->offsetY;
}

// Functions in this file (original names from the debug build):
//   TextRender::onReadPlainText(Text const*) (0x020a1244)

extern u8 textRenderCanvas_opsTable[]; // table stored at +0x18 of the renderer
extern u8 msgGlyphColorMapIndex[]; // word the plain text stores the flag byte into
// Knife::Message::Text members used here (the class is in engine/text_tokenizer.h, which clashes with the game headers)
namespace Knife {
namespace Message {
class Text {
public:
    void clear(void);
    u32 readFirstCharacter(u32 *out) const;
};
}
}

// Copy of a Knife::Message::Text (three words)
typedef struct KnifeMsgTextPlain {
    u32 a;
    u32 b;
    u32 c;
} KnifeMsgTextPlain;

// Text renderer fields used by onReadPlainText
typedef struct KnifeTextRenderPlain {
    u8 unk_00[0x04];
    u8 sub[0x14];       // 0x04: object passed to NNS_G2dCharCanvasDrawChar
    void *table;        // 0x18: set to textRenderCanvas_opsTable
    u8 unk_1c[0x30 - 0x1c];
    s16 posX;           // 0x30
    s16 posY;           // 0x32
    u8 unk_34[0x78 - 0x34];
    u8 colorMapIndex;          // 0x78
    u8 unk_79[0x84 - 0x79];
    u8 textDrawn;          // 0x84: set to 1
} KnifeTextRenderPlain;

extern "C" void Knife_Message_TextRender_onReadPlainText(void *a, const void *text);
void Knife_Message_TextRender_onReadPlainText(void *a, const void *text) {
    KnifeTextRenderPlain *self = (KnifeTextRenderPlain *)a;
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
    self->table = textRenderCanvas_opsTable;
    *(u32 *)msgGlyphColorMapIndex = self->colorMapIndex;
    advance = (s16)NNS_G2dCharCanvasDrawChar((u8 *)self + 4, field, self->posX, self->posY, 1, (u16)ch);
    self->textDrawn = 1;
    self->posX = self->posX + advance;
}

// Advance to the next line and recalculate its horizontal starting position.
void Knife_Message_TextRender_onReadNewLine(void *a) {
    KnifeTextRender *self = (KnifeTextRender *)a;

    self->centerIndex++;
    if (self->centered == 0) {
        self->startX = 0;
    } else {
        self->startX = (self->widthCells * 8 - self->centering[self->centerIndex]) / 2;
    }
    self->posY = self->posY + self->lineHeight;
}
