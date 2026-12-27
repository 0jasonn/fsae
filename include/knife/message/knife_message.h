#ifndef KNIFE_MESSAGE_KNIFE_MESSAGE_H
#define KNIFE_MESSAGE_KNIFE_MESSAGE_H

#include "engine/functions.h"
#include "knife/message/knife_canvas.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/tcl_layout.h"

namespace Knife {
namespace Message {

struct KNIFE_MSGSYS;

// Text renderer of the message window (Knife::Message::MessageTextRender). Only the fields the
// functions matched so far use are named; the rest is kept as bytes.
class MessageTextRender {
public:
    void clearCanvasLine(s32 line, s32 lines, s32 color);
    void setField34(u8 value);
    void setField35(u8 value);
    void clearField36(void);
    u8 getField36(void) const;
    void setSceneInfo(void *info);
    void setOffset(s32 x, s32 y); // (long, long): knife_msgLineChange passes the smulbb product without truncation
    void onReadAutoTag(u8 value);
    void onReadWaitTag(int value);
    void onReadBlankTag(int value);
    void onReadSelectTag(void);
    void onReadTextSETag(Voice voice);

    u8 unk_00[0x04];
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
void Knife_Message_KnifeInfoGetter_noop(void *a);
void Knife_Message_MessageTextRender_initWithCanvas(void *self, void *a, void *b, u16 c, u32 d, u32 e, u32 f, u32 g);
void Knife_Message_MessageTextRender_onReadNextTag(void *a);
void Knife_Message_MessageTextRender_onReadSyncTag(Knife::Message::MessageTextRender *self);
extern u8 msgSelectState[]; // select and sync state: 1 while a message waits for the window to close, 2 after it
void Knife_Message_MessageTextRender_onReadCenterTag(void);
void Knife_Message_MessageTextRender_onReadRightTag(void);
void Knife_Message_MessageTextRender_onReadSizeTag(void);
void Knife_Message_MessageTextRender_onReadRubyBeginTag(void);
void Knife_Message_MessageTextRender_onReadRubyEndTag(void);
void Knife_Message_TextRender_setOffsetY(struct KnifeTextRender *self, u8 value);
void Knife_Message_TextRender_setLineHeight(struct KnifeTextRender *self, u8 value);
void Knife_Message_TextRender_onReadWaitTag(void);
void Knife_Message_TextRender_onReadAutoTag(void);
void Knife_Message_TextRender_onReadSyncTag(void);
void Knife_Message_TextRender_onReadNextTag(void);
void Knife_Message_TextRender_onReadRightTag(void);
void Knife_Message_TextRender_onReadSizeTag(void);
void Knife_Message_TextRender_onReadColorTag(void);
void Knife_Message_TextRender_onReadRubyBeginTag(void);
void Knife_Message_TextRender_onReadRubyEndTag(void);
void Knife_Message_TextRender_onTerminate(void);
void Knife_Message_TextLengthAnalyzer_onReadRubyEndTag(void);
void Knife_Message_TextLengthAnalyzer_onReadRubyBeginTag(void);
void Knife_Message_TextLengthAnalyzer_onReadColorTag(void);
void Knife_Message_TextLengthAnalyzer_onReadSizeTag(void);
void Knife_Message_TextLengthAnalyzer_onReadRightTag(void);
void Knife_Message_TextLengthAnalyzer_onReadCenterTag(void);
void Knife_Message_TextLengthAnalyzer_onReadBlankTag(void);
void Knife_Message_TextLengthAnalyzer_onReadButtonTag(void);
void Knife_Message_TextLengthAnalyzer_onReadPictTag(void);
void Knife_Message_TextLengthAnalyzer_onReadTextSETag(void);
void Knife_Message_TextLengthAnalyzer_onReadSelectTag(void);
void Knife_Message_TextLengthAnalyzer_onReadNextTag(void);
void Knife_Message_TextLengthAnalyzer_onReadSyncTag(void);
void Knife_Message_TextLengthAnalyzer_onReadAutoTag(void);
void Knife_Message_TextLengthAnalyzer_onReadWaitTag(void);
}

extern "C" void Knife_Message_MessageTextRender_changePalette(Knife::Message::MessageTextRender *self, u8 palette); // 0x020a0dfc

#endif
