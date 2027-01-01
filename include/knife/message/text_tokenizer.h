#ifndef KNIFE_MESSAGE_TEXT_TOKENIZER_H
#define KNIFE_MESSAGE_TEXT_TOKENIZER_H

#include "types.h"
#include "knife/message/kmsgreader.h"
#include "engine/engine_bytes_api.h"

// Knife::Message::TextTokenizer, Knife::Message::Text and the enums used by the tag handlers (0x0208e4e0 to
// 0x02094000). The constructor of TextTokenizer is a plain function and its destructors are named slots (the last two):
// real ones would make the compiler emit further copies that the ROM does not have.

namespace Knife {
namespace Message {

// Language of the message text (values not known yet)
typedef enum Language { LANGUAGE_0, LANGUAGE_1, LANGUAGE_2, LANGUAGE_3, LANGUAGE_4, LANGUAGE_5, LANGUAGE_6, LANGUAGE_7 } Language;

// Voice of a speech tag (values not known yet)
typedef enum Voice { VOICE_0, VOICE_1, VOICE_2, VOICE_3 } Voice;

// Placeholders for the tag argument types (values not known yet)
typedef enum Pictogram { PICTOGRAM_UNKNOWN } Pictogram;
typedef enum Button { BUTTON_UNKNOWN } Button;
typedef enum ColorType { COLOR_TYPE_UNKNOWN } ColorType;

class IAppInfoGetter;
class ICharacterEncodingScheme;
class TextReader;
class ITokenAnalyzer;
class Text;

// Knife::Message::ITokenAnalyzer: the interface the tokens analyze with. Each token passes its value to the handler of
// its tag. Declared without definitions, so no vtable is emitted.
class ITokenAnalyzer {
public:
    virtual void onReadPlainText(const Text *text);
    virtual void onReadNewLine(void);
    virtual void onReadWaitTag(s32 value);
    virtual void onReadAutoTag(s32 value);
    virtual void onReadSyncTag(void);
    virtual void onReadNextTag(u32 value);
    virtual void onReadSelectTag(void);
    virtual void onReadTextSETag(Voice voice);
    virtual void onReadPictTag(Pictogram pictogram);
    virtual void onReadButtonTag(Button button);
    virtual void onReadBlankTag(s32 value);
    virtual void onReadCenterTag(void);
    virtual void onReadRightTag(void);
    virtual void onReadSizeTag(s32 value);
    virtual void onReadColorTag(ColorType color);
    virtual void onReadRubyBeginTag(const Text *text);
    virtual void onReadRubyEndTag(void);
    virtual void onReadTerminate(void);
};

// Knife::Message::Token: the base class of the tokens (texttoken.h). Only the destructor has a body, so no vtable is
// emitted.
class Token {
public:
    virtual ~Token() {}
    virtual s32 getLength(void) const;
    virtual BOOL isEOL(void) const;
    virtual BOOL getText(Text *out) const;
    virtual s32 analyze(ITokenAnalyzer *analyzer, int index) const;
};

// Knife::Message::TextReader (only the cancel method is used here; readData and the rest live in other units)
class TextReader {
public:
    void cancel(void);
};

// Knife::Message::ICharacterEncodingScheme: slot 0 reads the first character, slot 1 gives the length of a string
class ICharacterEncodingScheme {
public:
    virtual u32 readFirstCharacter(const void *data, u32 size, u32 *out) const;
    virtual u32 getLength(const void *data, u32 size) const;
    virtual u32 convert(void *out, u32 outSize, s32 character) const;
};

const ICharacterEncodingScheme *getDefaultCES(Language language); // 0x0208fc14

// Knife::Message::Text (12 bytes): a string with its character encoding scheme, the data pointer and the size in bytes.
class Text {
public:
    // The constructor Text(const u16 *) (0x0208f9dc) is the plain function Knife_Message_Text_Text below: a real one
    // makes mwcc emit two copies (C1/C2) that our link cannot drop.
    void clear(void);       // zeroes the three fields (0x0208f9c8)
    void set(ICharacterEncodingScheme *ces, const void *data, u32 size); // 0x0208fa0c
    u32 readFirstCharacter(u32 *out) const;               // 0x0208fa14
    u32 readFirstCharacterAndStep(u32 *out);              // 0x0208fa54
    u32 getLength(void) const;                            // 0x0208fac0
    u32 convert(void *out, u32 outSize, const ICharacterEncodingScheme *dstCes) const; // 0x0208faf4
    // Fills the fields in place. The scheme and the size are taken by reference: the callers read them after the data.
    void setFields(const void *newData, ICharacterEncodingScheme *const &newCes, const u32 &newSize) {
        ces = newCes;
        data = newData;
        size = newSize;
    }

    ICharacterEncodingScheme *ces; // 0x00
    const void *data;              // 0x04
    u32 size;                      // 0x08: bytes
};

// Knife::Message::IAppInfoGetter: the application's info for the tags. Declared without definitions, so no vtable is
// emitted (the implementation is KnifeInfoGetter).
class IAppInfoGetter {
public:
    virtual s32 getVariable(s32 id) const;           // number for a value tag
    virtual void getText(s32 id, Text *text) const;  // name invented: text for the player name tag
};

// Full-width conversion: one character (0x0208fc84, ces.cpp) and a whole text (0x0208fca8)
s32 convertToFullWidth(s32 character);
u32 convertToFullWidth(void *out, u32 outSize, const ICharacterEncodingScheme *dstCes, const Text *text);

}
}
extern "C" Knife::Message::Text *Knife_Message_Text_Text(Knife::Message::Text *self, const u16 *str);
namespace Knife {
namespace Message {


// Knife::Message::TextTokenizer. The tokens are allocated from the pool at poolBase: objects grow down from the top,
// the token pointer array grows up from the bottom (tokens).
class TextTokenizer {
public:
    BOOL tokenize(u32 textId, Language language, const IAppInfoGetter *appInfo);
    BOOL tokenize(const u16 *str);
    BOOL tokenize(const Text *text);
    void changeMemoryPool(void *pool, u32 size);
    BOOL duplicateText(Text *dst, const Text *src);
    void cleanupTokens(void);

    virtual void onBegin(TextReader *reader, const Text *text);
    virtual void onEnd(bool first, bool second);
    virtual void onReadPlainText(const Text *text);
    virtual void onReadNewLine(void);
    virtual void onReadWaitTag(s32 value);
    virtual void onReadAutoTag(s32 value);
    virtual void onReadSyncTag(void);
    virtual void onReadNextTag(u32 value);
    virtual void onReadSelectTag(void);
    virtual void onReadTextSETag(Voice voice);
    virtual void onReadPictTag(Pictogram pictogram);
    virtual void onReadValueTag(s32 value);
    virtual void onReadButtonTag(Button button);
    virtual void onReadBlankTag(s32 value);
    virtual void onReadPlayerNameTag(s32 value);
    virtual void onReadSPSwitchTag(s32 value, const Text *first, const Text *second);
    virtual void onReadCenterTag(void);
    virtual void onReadRightTag(void);
    virtual void onReadSizeTag(s32 value);
    virtual void onReadColorTag(ColorType color);
    virtual void onReadRubyBeginTag(const Text *text);
    virtual void onReadRubyEndTag(void);
    virtual void onReadError(void);
    virtual void *dtor(void);         // the destructor
    virtual void *deletingDtor(void); // the destructor that also frees the object

    KMsgFileReader msgFile;        // 0x04: the message file (16 bytes)
    void *poolBase;                // 0x14
    u32 poolSize;                  // 0x18
    u32 poolUsed;                  // 0x1c: bytes taken from the top of the pool
    Token **tokens;                // 0x20
    s32 tokenCount;                // 0x24
    TextReader *textReader;        // 0x28: the active reader, set by onBegin and cleared at the end of onEnd. The tag
                                   // handlers cancel it when the pool overflows.
    const IAppInfoGetter *appInfo; // 0x2c
    u32 textId;                    // 0x30
    s32 language;                  // 0x34: -1 when the text is not a message file entry
    u8 overflow;                   // 0x38: set when the pool has no room left
};

}
}

extern "C" {
void *Knife_Message_TextTokenizer_TextTokenizer(void *self);
BOOL Knife_Message_TextTokenizer_initialize(void *self, const void *data, u32 size, void *pool, u32 poolSize);
void Knife_Message_TextTokenizer_finalize(void *self);
extern void *_ZTVN5Knife7Message13TextTokenizerE[]; // vtable: the first slot is entry 2
}

#endif
