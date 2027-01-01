#ifndef KNIFE_MESSAGE_TEXTLENGTH_H
#define KNIFE_MESSAGE_TEXTLENGTH_H

#include "knife/message/text_tokenizer.h"

namespace Knife {
namespace Message {

// Measures the lines of a text instead of drawing it (Knife::Message::TextLengthAnalyzer). The tags do not count.
class TextLengthAnalyzer : public ITokenAnalyzer {
public:
    TextLengthAnalyzer(); // defined under its symbol name: a real definition would give a second copy

    virtual void onReadPlainText(const Text *text);
    virtual void onReadNewLine(void);
    virtual void onReadWaitTag(int value) {
    }
    virtual void onReadAutoTag(int value) {
    }
    virtual void onReadSyncTag(void) {
    }
    virtual void onReadNextTag(u32 value) {
    }
    virtual void onReadSelectTag(void) {
    }
    virtual void onReadTextSETag(Voice voice) {
    }
    virtual void onReadPictTag(Pictogram pictogram) {
    }
    virtual void onReadButtonTag(Button button) {
    }
    virtual void onReadBlankTag(int value) {
    }
    virtual void onReadCenterTag(void) {
    }
    virtual void onReadRightTag(void) {
    }
    virtual void onReadSizeTag(int value) {
    }
    virtual void onReadColorTag(ColorType color) {
    }
    virtual void onReadRubyBeginTag(const Text *text) {
    }
    virtual void onReadRubyEndTag(void) {
    }
    virtual void onTerminate(void);

    s16 maxLength;     // 0x04
    s16 nonEmptyLines; // 0x06: lines with a count
    s16 emptyLines;    // 0x08: lines without a count
    s16 lineIndex;     // 0x0a: index into counts
    u16 counts[0x20];  // 0x0c: one count per line
    u16 charCount;     // 0x4c
};

}
}

extern "C" {
void _ZN5Knife7Message18TextLengthAnalyzerC1Ev(Knife::Message::TextLengthAnalyzer *self);
extern void *_ZTVN5Knife7Message18TextLengthAnalyzerE[]; // vtable: the first slot is entry 2
}

#endif
