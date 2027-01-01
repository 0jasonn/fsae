#ifndef KNIFE_MESSAGE_KNIFE_MESSAGE_H
#define KNIFE_MESSAGE_KNIFE_MESSAGE_H

#include "engine/functions.h"
#include "knife/message/knife_canvas.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/tcl_layout.h"

namespace Knife {
namespace Message {

struct KNIFE_MSGSYS;

// Text renderer of the message window (Knife::Message::MessageTextRender)
class MessageTextRender : public ITokenAnalyzer {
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
    virtual void onReadColorTag(ColorType colorType);
    virtual void onReadRubyBeginTag(const Text *text);
    virtual void onReadRubyEndTag(void);
    virtual void onTerminate(void);

    void clearCanvasLine(s32 line, s32 lines, s32 color);
    void setField34(u8 value);
    void setField35(u8 value);
    void clearField36(void);
    u8 getField36(void) const;
    void setSceneInfo(void *info);
    void setOffset(s32 x, s32 y); // (long, long): knife_msgLineChange passes the smulbb product without truncation

    s16 offsetX;   // 0x04
    s16 offsetY;   // 0x06
    void *buffer;  // 0x08: the buffer the text is drawn into
    NNSG2dCharCanvas canvas; // 0x0c: the text canvas (pBits, width and height in cells, colour depth)
    TclLayoutDrawer drawer; // 0x24: draws strings into the canvas
    s8 lineHeight; // 0x34: read with ldrsb
    u8 glyphOffsetY;
    u8 textDrawn;
    u8 unk_37;
    KNIFE_MSGSYS *sceneInfo; // 0x38: the message box this renderer belongs to
};

}
}

extern "C" {
void Knife_Message_MessageTextRender_initWithCanvas(void *self, void *a, void *b, u16 c, u32 d, u32 e, u32 f, u32 g);
extern u8 msgSelectState[]; // select and sync state: 1 while a message waits for the window to close, 2 after it
}

extern "C" void Knife_Message_MessageTextRender_changePalette(Knife::Message::MessageTextRender *self, u8 palette); // 0x020a0dfc

#endif
