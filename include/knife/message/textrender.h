#ifndef KNIFE_MESSAGE_TEXTRENDER_H
#define KNIFE_MESSAGE_TEXTRENDER_H

#include "engine/functions.h"
#include "knife/message/textrender_screen.h"
#include "knife/message/textrender_lifecycle.h"

namespace Knife {
namespace Message {

class RenderTarget;

// Text renderer (Knife::Message::TextRenderer). Its text tokenizer is embedded at +0x0c (TextTokenizer, 0x3c bytes; see
// engine/text_tokenizer.h). Only the fields the functions matched so far use are named.
class TextRenderer {
public:
    BOOL initialize(u32 poolSize);
    void finalize(void);
    s32 renderText(const RenderTarget *target, const u16 *str);
    void setScreenBuffer(void *buffer, bool isObj, s32 index);
    s32 getNumberOfTokens(void) const;
    void *getToken(s32 index) const;
    void resetContext(void);

    void *vtbl;                 // 0x00
    void *vtbl2;                // 0x04: second base (the thunks subtract 4 from this)
    u8 initialized;             // 0x08: set by initialize, cleared by finalize
    u8 unk_09[3];
    u8 tokenizer[0x3c];         // 0x0c: TextTokenizer
    void *pool;                 // 0x48: memory pool of the tokenizer
    u32 poolSize;               // 0x4c
    u8 sceneArgs[0x10];            // 0x50: cleared by finalize
    u32 target;                 // 0x60
    u32 mainPictogramRenderer;                 // 0x64: set by 0x020a510c
    u32 subPictogramRenderer;                 // 0x68: set by 0x020a5114
    void *screenBuffer[8];      // 0x6c: screen buffers (4 for BG, 4 for OBJ, see setScreenBuffer)
    void *tokenList;            // 0x8c: token list when set, otherwise the tokenizer's list
    s32 tokenListCount;         // 0x90
    u8 countingLines;                  // 0x94
    u8 measuringWidth;                  // 0x95
    u32 charSpacing;                 // 0x98
    u32 lineSpacing;                 // 0x9c
    u32 lineCount;                 // 0xa0
    u32 currentLine;                 // 0xa4: cleared by resetContext
    u32 lineWidth;                 // 0xa8
    u32 maxLineWidth;                 // 0xac
    u32 posX;                 // 0xb0: cleared by resetContext
    u32 posY;                 // 0xb4: cleared by resetContext
    u32 colorIndex;                 // 0xb8: cleared by resetContext
};

}
}

// Callback object of the text renderer (at +0x18): the clear function is at +4
typedef struct KnifeTextClearHook {
    u8 unk_00[4];
    void (*clear)(void *canvas, s32 mode);
} KnifeTextClearHook;

// Text render state (Knife::Message::TextRender). Only the fields the functions matched so far use are named.
typedef struct KnifeTextRender {
    u8 unk_00[4];
    void *canvas;        // 0x04: the canvas the clear function works on
    s32 widthCells;      // 0x08
    u8 unk_0c[0x18 - 0x0c];
    KnifeTextClearHook *hook; // 0x18
    u8 unk_1c[0x30 - 0x1c];
    s16 startX;          // 0x30
    s16 posY;          // 0x32: set from offsetY
    s16 centerIndex;     // 0x34
    u16 centering[0x10]; // 0x36: centering values, set by setCenteringParam
    u8 unk_56[0x76 - 0x56];
    s8 lineHeight;           // 0x76: step added to posY at each new line
    s8 offsetY;
    u8 colorMapIndex;
    u8 selectCount;      // 0x79: entries of selectTable in use
    u8 selectTable[8];   // 0x7a: x and y of each select entry, in cells
    u8 palette;
    u8 centered;           // 0x83: set by setField83
    u8 textDrawn;           // 0x84
} KnifeTextRender;

extern "C" {
void Knife_Message_TextRender_clearCanvas(void *a, s32 mode);
void Knife_Message_TextRender_onReadBlankTag(void *a, s32 value);
void Knife_Message_TextRender_onReadNewLine(void *a);
void Knife_Message_TextRender_onReadTextSETag(void *a);
void Knife_Message_TextRender_onReadSelectTag(void *a);
void Knife_Message_TextRender_setCenteringParam(void *a, s32 count, const u16 *values);
void Knife_Message_TextRender_setField83(void *a, u8 value);
void Knife_Message_TextRender_onReadCenterTag(void *a);
void Knife_Message_TextRender_setup(void *a);
u32 Knife_Message_TextRenderer_getField50(void *a, s32 index);
}

#endif
