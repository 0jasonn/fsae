#ifndef KNIFE_MESSAGE_TEXTTOKEN_H
#define KNIFE_MESSAGE_TEXTTOKEN_H

#include "types.h"
#include "engine/functions.h"
#include "knife/message/text_tokenizer.h"

// The tokens of the message text (Knife::Message::...Token), which TextTokenizer builds in its pool: one class per tag,
// with the value of the tag behind the vtable pointer. analyze passes the value to the handler of the analyzer and
// returns 1; the default members say that a tag holds no text, does not end a line and has no characters.
//
// Everything is inline, so the functions stand behind the code of texttokenizer.cpp, the one file that builds tokens.

namespace Knife {
namespace Message {

// Select tag
class SelectTagToken : public Token {
public:
    virtual ~SelectTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadSelectTag();
        return 1;
    }
};

// End of the text. It ends the last line.
class TerminateToken : public Token {
public:
    virtual ~TerminateToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return TRUE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadTerminate();
        return 1;
    }
};

// A run of characters
class PlainTextToken : public Token {
public:
    PlainTextToken() {
        text.clear();
        text.ces = NULL;
        text.data = NULL;
        text.size = 0;
        count = 0;
    }
    virtual ~PlainTextToken() {}
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual s32 getLength(void) const { return count; }
    // Copies the run out.
    virtual BOOL getText(Text *out) const {
        out->ces = text.ces;
        out->data = text.data;
        out->size = text.size;
        return TRUE;
    }
    // Passes the run from character index on to the analyzer. An index outside the run gives 0.
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        Text run;
        s32 i;

        run.ces = text.ces;
        run.data = text.data;
        run.size = text.size;
        if (index < 0 || index >= count) {
            return 0;
        }
        for (i = 0; i < index; i++) {
            run.readFirstCharacterAndStep(NULL);
        }
        analyzer->onReadPlainText(&run);
        return 1;
    }

    Text text; // 0x04: the run (scheme, data, size in bytes)
    s32 count; // 0x10: number of characters in the run
};

// Wait tag: the number of frames to wait
class WaitTagToken : public Token {
public:
    WaitTagToken() : value(0) {}
    virtual ~WaitTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadWaitTag(value);
        return 1;
    }

    s32 value; // 0x04
};

// Auto advance tag
class AutoTagToken : public Token {
public:
    AutoTagToken() : value(0) {}
    virtual ~AutoTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadAutoTag(value);
        return 1;
    }

    s32 value; // 0x04
};

// Sync tag
class SyncTagToken : public Token {
public:
    virtual ~SyncTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadSyncTag();
        return 1;
    }
};

// Next page tag
class NextTagToken : public Token {
public:
    NextTagToken() : value(0) {}
    virtual ~NextTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadNextTag(value);
        return 1;
    }

    u32 value; // 0x04
};

// New line
class NewLineToken : public Token {
public:
    virtual ~NewLineToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return TRUE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadNewLine();
        return 1;
    }
};

// Sound tag
class TextSETagToken : public Token {
public:
    TextSETagToken() : voice((Voice)0) {}
    virtual ~TextSETagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadTextSETag(voice);
        return 1;
    }

    Voice voice; // 0x04
};

// Picture tag. It counts as one character.
class PictTagToken : public Token {
public:
    PictTagToken() : pictogram((Pictogram)0) {}
    virtual ~PictTagToken() {}
    virtual s32 getLength(void) const { return 1; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadPictTag(pictogram);
        return 1;
    }

    Pictogram pictogram; // 0x04
};

// Button tag. It counts as one character.
class ButtonTagToken : public Token {
public:
    ButtonTagToken() : button((Button)0) {}
    virtual ~ButtonTagToken() {}
    virtual s32 getLength(void) const { return 1; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadButtonTag(button);
        return 1;
    }

    Button button; // 0x04
};

// Blank tag: the width of the gap
class BlankTagToken : public Token {
public:
    BlankTagToken() : value(0) {}
    virtual ~BlankTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadBlankTag(value);
        return 1;
    }

    s32 value; // 0x04
};

// Centring tag
class CenterTagToken : public Token {
public:
    virtual ~CenterTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadCenterTag();
        return 1;
    }
};

// Right alignment tag
class RightTagToken : public Token {
public:
    virtual ~RightTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadRightTag();
        return 1;
    }
};

// Size tag
class SizeTagToken : public Token {
public:
    SizeTagToken() : size(0) {}
    virtual ~SizeTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadSizeTag(size);
        return 1;
    }

    s32 size; // 0x04
};

// Colour tag
class ColorTagToken : public Token {
public:
    ColorTagToken() : color((ColorType)0) {}
    virtual ~ColorTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadColorTag(color);
        return 1;
    }

    ColorType color; // 0x04
};

// Ruby begin tag: holds a copy of the ruby text
class RubyBeginTagToken : public Token {
public:
    RubyBeginTagToken() {
        text.clear();
        text.ces = NULL;
        text.data = NULL;
        text.size = 0;
    }
    virtual ~RubyBeginTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadRubyBeginTag(&text);
        return 1;
    }

    Text text; // 0x04
};

// Ruby end tag
class RubyEndTagToken : public Token {
public:
    virtual ~RubyEndTagToken() {}
    virtual s32 getLength(void) const { return 0; }
    virtual BOOL isEOL(void) const { return FALSE; }
    virtual BOOL getText(Text *out) const { return FALSE; }
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const {
        analyzer->onReadRubyEndTag();
        return 1;
    }
};

}
}

#endif
