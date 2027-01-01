#ifndef KNIFE_MESSAGE_TEXTRENDER_H
#define KNIFE_MESSAGE_TEXTRENDER_H

#include "engine/functions.h"
#include "knife/message/message_classes.h"
#include "knife/message/knife_canvas.h"
#include "knife/message/tcl_layout.h"

namespace Knife {
namespace Message {

// Renderer of the texts of windows and dialogs (Knife::Message::TextRender). Only the fields the functions use are named.
class TextRender : public ITokenAnalyzer {
public:
    virtual void onReadPlainText(const Text *text);
    virtual void onReadNewLine(void);
    virtual void onReadWaitTag(int value);
    virtual void onReadAutoTag(int value);
    virtual void onReadSyncTag(void);
    virtual void onReadNextTag(u32 value);
    virtual void onReadSelectTag(void);
    virtual void onReadTextSETag(Voice voice);
    virtual void onReadPictTag(Pictogram pictogram);
    virtual void onReadButtonTag(Button button);
    virtual void onReadBlankTag(int value);
    virtual void onReadCenterTag(void);
    virtual void onReadRightTag(void);
    virtual void onReadSizeTag(int value);
    virtual void onReadColorTag(ColorType color);
    virtual void onReadRubyBeginTag(const Text *text);
    virtual void onReadRubyEndTag(void);
    virtual void onTerminate(void) {
    }

    NNSG2dCharCanvas canvas; // 0x04: the text canvas
    TclLayoutDrawer drawer;  // 0x1c: draws strings into the canvas
    u8 *screenBuffer;    // 0x2c: map the window is drawn into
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
    u8 centered;           // 0x83: set by setCentered
    u8 textDrawn;           // 0x84
};

}
}

extern "C" {
void Knife_Message_TextRender_setOffsetY(Knife::Message::TextRender *self, u8 value);
void Knife_Message_TextRender_setLineHeight(Knife::Message::TextRender *self, u8 value);
void Knife_Message_TextRender_clearCanvas(void *a, s32 mode);
void Knife_Message_TextRender_setCenteringParam(void *a, s32 count, const u16 *values);
void Knife_Message_TextRender_setCentered(void *a, u8 value);
void Knife_Message_TextRender_setup(void *a);
}

#endif
