#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/kmsgreader.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttokenize.h"
#include "knife/message/texttoken.h"
#include "knife/message/texttags.h"

// TextTokenizer: constructor, destructors, initialize and finalize, the tokenize overloads, the tag handlers,
// duplicateText and cleanupTokens. The inline members of the tokens (texttoken.h) follow them in the ROM.
//
// Each tag handler constructs one token in the pool and records it in the token list. The tokens grow down from the top
// of the pool while the list grows up from the bottom. When the pool has no room the handler cancels the reader and
// sets the overflow flag.

// Placement form of operator new: returns the given address, to construct a token in the pool.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// Constructor: sets the vtable, constructs the embedded reader, clears the token pool and finalizes the tokenizer.
// Returns self.
void *Knife_Message_TextTokenizer_TextTokenizer(void *self) {
    Knife::Message::TextTokenizer *tokenizer;

    tokenizer = (Knife::Message::TextTokenizer *)self;
    *(void **)tokenizer = &_ZTVN5Knife7Message13TextTokenizerE[2];
    Knife_Message_KMsgFileReader_KMsgFileReader(&tokenizer->msgFile);
    tokenizer->poolBase = NULL;
    tokenizer->poolSize = 0;
    tokenizer->poolUsed = 0;
    tokenizer->tokens = NULL;
    tokenizer->tokenCount = 0;
    Knife_Message_TextTokenizer_finalize(self);
    return self;
}

namespace Knife {
namespace Message {

// Destructor: finalizes the tokenizer and destroys the embedded reader.
void *TextTokenizer::dtor(void) {
    *(void **)this = &_ZTVN5Knife7Message13TextTokenizerE[2];
    Knife_Message_TextTokenizer_finalize(this);
    msgFile.KMsgFileReader::dtor();
    return this;
}

// Deleting destructor: as the destructor, then frees the object.
void *TextTokenizer::deletingDtor(void) {
    *(void **)this = &_ZTVN5Knife7Message13TextTokenizerE[2];
    Knife_Message_TextTokenizer_finalize(this);
    msgFile.KMsgFileReader::dtor();
    operator delete(this);
    return this;
}

}
}

// TextTokenizer::initialize(void const*, unsigned long, void*, unsigned long) (0x0208e450): finalizes the tokenizer,
// reads the message file from data, and sets the pool when the file was accepted. FALSE when the file is not valid.
BOOL Knife_Message_TextTokenizer_initialize(void *self, const void *data, u32 size, void *pool, u32 poolSize) {
    Knife::Message::TextTokenizer *tokenizer;

    tokenizer = (Knife::Message::TextTokenizer *)self;
    Knife_Message_TextTokenizer_finalize(self);
    if (Knife_Message_KMsgFileReader_initialize(&tokenizer->msgFile, data, size) == 0) {
        return 0;
    }
    tokenizer->changeMemoryPool(pool, poolSize);
    return 1;
}

// TextTokenizer::finalize() (0x0208e49c): cleans up the tokens, finalizes the message file and clears the state
void Knife_Message_TextTokenizer_finalize(void *self) {
    Knife::Message::TextTokenizer *tokenizer;

    tokenizer = (Knife::Message::TextTokenizer *)self;
    tokenizer->cleanupTokens();
    tokenizer->msgFile.finalize();
    tokenizer->poolBase = NULL;
    tokenizer->poolSize = 0;
    tokenizer->poolUsed = 0;
    tokenizer->tokens = NULL;
    tokenizer->tokenCount = 0;
    tokenizer->appInfo = NULL;
    tokenizer->textId = 0;
    tokenizer->language = -1;
    tokenizer->overflow = 0;
}

namespace Knife {
namespace Message {

// Finds the text of the id and reads its data for the language into tokens with a TextReader. FALSE when the id or the
// language has no text, when the reader fails or when the pool overflowed.
BOOL TextTokenizer::tokenize(u32 textId, Language language, const IAppInfoGetter *appInfo) {
    u32 reader[6]; // the TextReader (0x18 bytes, plain functions below)
    LocalizedText localized;
    Text *end;
    Text *cur;
    Text *langText;
    BOOL readOk;
    BOOL result;

    cleanupTokens();
    cur = localized.texts;
    end = localized.texts + 10;
    do {
        cur->clear();
        cur++;
    } while (cur < end);
    if (!Knife_Message_KMsgFileReader_findLocalizedTextByTextID(&msgFile, textId, &localized)) {
        return 0;
    }
    langText = &localized.texts[language];
    if (langText->data == NULL) {
        return 0;
    }
    this->textId = textId;
    this->language = language;
    this->appInfo = appInfo;
    Knife_Message_TextReader_TextReader(reader);
    readOk = Knife_Message_TextReader_readData(reader, langText, this);
    this->appInfo = NULL;
    if (readOk == 0) {
        Knife_Message_TextReader_dtor_TextReader_0a23e8(reader);
        return 0;
    }
    result = (overflow == 0);
    Knife_Message_TextReader_dtor_TextReader_0a23e8(reader);
    return result;
}

// TextTokenizer::tokenize(unsigned short const*) (0x0208e5c4): wraps the string in a Text and tokenizes that
BOOL TextTokenizer::tokenize(const u16 *str) {
    Text text;

    Knife_Message_Text_Text(&text, str);

    return tokenize(&text);
}

// TextTokenizer::tokenize(Text const*) (0x0208e5f0): clears the source fields, runs onBegin, onReadPlainText and onEnd.
// The result is FALSE once the pool overflowed.
BOOL TextTokenizer::tokenize(const Text *text) {
    s32 zero;

    cleanupTokens();
    zero = 0;
    textId = zero;
    language = zero - 1;
    appInfo = (const IAppInfoGetter *)zero;
    textReader = (TextReader *)zero;
    onBegin(0, text);
    onReadPlainText(text);
    onEnd(false, false);
    if (overflow == 0) {
        return 1;
    }
    return 0;
}

// TextTokenizer::changeMemoryPool(void*, unsigned long) (0x0208e670): sets the pool, clears it and empties the token
// list
void TextTokenizer::changeMemoryPool(void *pool, u32 size) {
    cleanupTokens();
    poolBase = pool;
    poolSize = size;
    poolUsed = 0;
    memset(pool, 0, size);
    tokenCount = 0;
    tokens = (Token **)poolBase;
}

// Takes a token from the top of the pool, constructs it and adds it to the token list. Returns FALSE when the pool has
// no room for the token and its list entry.
template <class T>
inline BOOL allocToken(TextTokenizer *self, T **out) {
    u32 freeBytes = self->poolSize - self->poolUsed;
    u8 *top = (u8 *)self->poolBase + freeBytes;
    T *token;

    if (freeBytes - self->tokenCount * 4 < sizeof(T) + sizeof(Token *)) {
        return FALSE;
    }
    self->poolUsed += sizeof(T);
    token = new (top - sizeof(T)) T;
    *out = token;
    self->tokens[self->tokenCount] = token;
    self->tokenCount += 1;
    return TRUE;
}

// Slot 0 of the vtable (0x0208e6b4): stores the reader. The text argument is not used.
void TextTokenizer::onBegin(TextReader *newReader, const Text *text) {
    textReader = newReader;
}

// Appends the terminating token when the pool has room, then clears the reader.
void TextTokenizer::onEnd(bool, bool) {
    TerminateToken *token;

    if (overflow != 0 || !allocToken(this, &token)) {
        overflow = 1;
    }
    textReader = NULL;
}

// Copies the run into a PlainTextToken at the top of the pool; cancels the reader and sets the overflow flag when the
// pool has no room.
void TextTokenizer::onReadPlainText(const Text *text) {
    Text copy;
    PlainTextToken *token;

    copy.clear();
    token = NULL;
    if (!allocToken(this, &token)) {
        Knife_Message_TextReader_cancel(textReader);
        overflow = 1;
        return;
    }
    if (!Knife_Message_TextTokenizer_duplicateText(this, &copy, text)) {
        Knife_Message_TextReader_cancel(textReader);
        overflow = 1;
        return;
    }
    token->text.ces = copy.ces;
    token->text.data = copy.data;
    token->text.size = copy.size;
    token->count = token->text.getLength();
}

// Records a newline token or cancels the reader when the pool overflows.
void TextTokenizer::onReadNewLine(void) {
    NewLineToken *token;

    if (allocToken(this, &token)) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a wait token with the number of frames to the list; cancels the read when the pool is full.
void TextTokenizer::onReadWaitTag(s32 value) {
    WaitTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a auto advance token with its value to the list; cancels the read when the pool is full.
void TextTokenizer::onReadAutoTag(s32 value) {
    AutoTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a sync tag token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadSyncTag(void) {
    SyncTagToken *token;

    if (allocToken(this, &token)) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a next page token with its value to the list; cancels the read when the pool is full.
void TextTokenizer::onReadNextTag(u32 value) {
    NextTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a select tag token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadSelectTag(void) {
    SelectTagToken *token;

    if (allocToken(this, &token)) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a sound token with the voice to the list; cancels the read when the pool is full.
void TextTokenizer::onReadTextSETag(Voice voice) {
    TextSETagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->voice = voice;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a picture token with the pictogram to the list; cancels the read when the pool is full.
void TextTokenizer::onReadPictTag(Pictogram pictogram) {
    PictTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->pictogram = pictogram;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// TextTokenizer::onReadValueTag(int) (0x0208ec90): localizes the number that slot 0 of the app info gives and passes
// the text to onReadPlainText
void TextTokenizer::onReadValueTag(s32 value) {
    u8 buf[0x40];
    Text text;
    s32 number;
    u32 length;

    number = appInfo->getVariable(value);
    length = Knife_Message_localizeValue(buf, 0x40, (const ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4(),
                                         (Language)language, number);
    text.clear();
    text.ces = (ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4();
    text.data = buf;
    text.size = length;
    onReadPlainText(&text);
}

// Adds a button token with the button to the list; cancels the read when the pool is full.
void TextTokenizer::onReadButtonTag(Button button) {
    ButtonTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->button = button;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a blank token with the width to the list; cancels the read when the pool is full.
void TextTokenizer::onReadBlankTag(s32 value) {
    BlankTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// TextTokenizer::onReadPlayerNameTag(int) (0x0208ee24): slot 1 of the app info fills a text for the value
void TextTokenizer::onReadPlayerNameTag(s32 value) {
    Text text;

    text.clear();
    appInfo->getText(value, &text);
    onReadPlainText(&text);
}

// TextTokenizer::onReadSPSwitchTag(int, Text const*, Text const*) (0x0208ee74): the second text when the number
// given by slot 0 is plural, the first otherwise
void TextTokenizer::onReadSPSwitchTag(s32 value, const Text *first, const Text *second) {
    Text text;
    s32 number;

    text.clear();
    number = getGrammaticalNumber((Language)language, appInfo->getVariable(value));
    if (number == 0) {
        text = *first;
    } else {
        text = *second;
    }
    onReadPlainText(&text);
}

// Adds a centring tag token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadCenterTag(void) {
    CenterTagToken *token;

    if (allocToken(this, &token)) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a right alignment tag token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadRightTag(void) {
    RightTagToken *token;

    if (allocToken(this, &token)) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a size token with the size to the list; cancels the read when the pool is full.
void TextTokenizer::onReadSizeTag(s32 value) {
    SizeTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->size = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a colour token with the colour to the list; cancels the read when the pool is full.
void TextTokenizer::onReadColorTag(ColorType color) {
    ColorTagToken *token = NULL;

    if (allocToken(this, &token)) {
        token->color = color;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a ruby begin token with a copy of the ruby text to the list; cancels the read when the pool is full or the copy
// fails.
void TextTokenizer::onReadRubyBeginTag(const Text *text) {
    Text copy;
    RubyBeginTagToken *token;

    copy.clear();
    token = NULL;
    if (!allocToken(this, &token)) {
        Knife_Message_TextReader_cancel(textReader);
        overflow = 1;
        return;
    }
    if (Knife_Message_TextTokenizer_duplicateText(this, &copy, text) == 0) {
        Knife_Message_TextReader_cancel(textReader);
        overflow = 1;
        return;
    }
    token->text = copy;
}

// Adds a ruby end token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadRubyEndTag(void) {
    RubyEndTagToken *token;

    if (allocToken(this, &token)) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Slot 22 of the vtable (0x0208f29c): marks the tokenizer as overflowed
void TextTokenizer::onReadError(void) {
    overflow = 1;
}

}
}

using namespace Knife::Message;

// TextTokenizer::duplicateText(Text*, Text const*) (0x0208f2a8)
BOOL Knife_Message_TextTokenizer_duplicateText(void *selfArg, Text *dst, const Text *src) {
    TextTokenizer *self = (TextTokenizer *)selfArg;
    u32 aligned;
    u32 freeBytes;
    u32 room;
    u8 *data;
    u8 *top;

    aligned = (src->size + 3) & ~3;
    freeBytes = self->poolSize - self->poolUsed;
    room = freeBytes - self->tokenCount * 4;
    top = (u8 *)self->poolBase + freeBytes;
    dst->ces = NULL;
    dst->data = NULL;
    dst->size = 0;
    if (aligned > room) {
        return 0;
    }
    data = top - aligned;
    self->poolUsed += aligned;
    memcpy(data, src->data, src->size);
    dst->ces = src->ces;
    dst->data = data;
    dst->size = src->size;
    return 1;
}

namespace Knife {
namespace Message {

// TextTokenizer::cleanupTokens() (0x0208f32c): calls the complete dtor (slot 0) of each token, then clears the pool and
// empties the token list. Does nothing when there is no pool.
void TextTokenizer::cleanupTokens(void) {
    s32 i;

    if (poolBase == NULL) {
        return;
    }
    for (i = 0; i < tokenCount; i++) {
        tokens[i]->~Token();
    }
    memset(poolBase, 0, poolSize);
    poolUsed = 0;
    tokenCount = 0;
}

}
}
