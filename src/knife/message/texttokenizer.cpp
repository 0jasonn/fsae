#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/kmsgreader.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttokenizer_api.h"
#include "knife/message/texttokenize.h"
#include "knife/message/texttoken.h"
#include "knife/message/texttags.h"
#include "knife/message/value_token.h"

// TextTokenizer: constructor, destructors, initialize and finalize, the tokenize overloads, the tag handlers,
// duplicateText and cleanupTokens; KMsgFileReader::offsetToAddress comes first.
//
// Each tag handler pushes one token onto the pool (vtable, then the tag value when it has one) and records it in the
// token list. Pool objects grow down from the top while the token pointer array grows up from the bottom. When the pool
// has no room the handler cancels the reader and sets the overflow flag. 8-byte tokens need 12 bytes free (with the
// list entry), 4-byte tokens need 8, the ruby begin token needs 20 and holds a copy of its text.

extern "C" Knife::Message::KMsgFileReader *Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1a4(Knife::Message::KMsgFileReader *self);

// Knife::Message::KMsgFileReader::offsetToAddress (0x0208e3a0): the address of an offset in the file data (0 gives NULL)
extern "C" void *Knife_Message_KMsgFileReader_offsetToAddress(Knife::Message::KMsgFileReader *self, u32 offset);
void *Knife_Message_KMsgFileReader_offsetToAddress(Knife::Message::KMsgFileReader *self, u32 offset) {
    if (offset == 0) {
        return NULL;
    }
    return (u8 *)self->data + offset;
}

// TextTokenizer ctor (0x0208e3b4): sets the vtable, constructs the embedded reader, clears the token pool
// and finalizes the tokenizer. Kept as a plain extern "C" function.
extern "C" void *Knife_Message_TextTokenizer_ctor_08e3b4(void *self);
void *Knife_Message_TextTokenizer_ctor_08e3b4(void *self) {
    Knife::Message::TextTokenizer *tokenizer;

    tokenizer = (Knife::Message::TextTokenizer *)self;
    *(void **)tokenizer = Knife_Message_TextTokenizer_vtable;
    Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1a4(&tokenizer->msgFile);
    tokenizer->poolBase = NULL;
    tokenizer->poolSize = 0;
    tokenizer->poolUsed = 0;
    tokenizer->tokens = NULL;
    tokenizer->tokenCount = 0;
    Knife_Message_TextTokenizer_finalize(self);
    return self;
}

// TextTokenizer::~TextTokenizer, non-deleting dtor (0x0208e3f8)
void *Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8(void *selfv) {
    Knife::Message::TextTokenizer *self = (Knife::Message::TextTokenizer *)selfv;
    *(void **)self = Knife_Message_TextTokenizer_vtable;
    Knife_Message_TextTokenizer_finalize(self);
    gz_Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1c4(&self->msgFile);
    return self;
}

// TextTokenizer::~TextTokenizer, deleting dtor (0x0208e420): as above, then frees the block
void *Knife_Message_TextTokenizer_dtor_TextTokenizer_08e420(void *selfv) {
    Knife::Message::TextTokenizer *self = (Knife::Message::TextTokenizer *)selfv;
    *(void **)self = Knife_Message_TextTokenizer_vtable;
    Knife_Message_TextTokenizer_finalize(self);
    gz_Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1c4(&self->msgFile);
    operator delete(self);
    return self;
}

// TextTokenizer::initialize(void const*, unsigned long, void*, unsigned long) (0x0208e450): finalizes the tokenizer,
// reads the message file from data, and sets the pool when the file was accepted. FALSE when the file is not valid.
extern "C" BOOL Knife_Message_TextTokenizer_initialize(void *self, const void *data, u32 size, void *pool, u32 poolSize);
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

// TextTokenizer::changeMemoryPool(void*, unsigned long) (0x0208e670): sets the pool, clears it and empties the token list
void TextTokenizer::changeMemoryPool(void *pool, u32 size) {
    cleanupTokens();
    poolBase = pool;
    poolSize = size;
    poolUsed = 0;
    Mem_Set(pool, 0, size);
    tokenCount = 0;
    tokens = (Token **)poolBase;
}

// Slot 0 of the vtable (0x0208e6b4): stores the reader. The text argument is not used.
void TextTokenizer::onBegin(TextReader *newReader, const Text *text) {
    textReader = newReader;
}

// Appends the terminating token when the pool has room, then clears the reader.
void TextTokenizer::onEnd(bool, bool) {
    BOOL ok;
    u32 freeBytes;
    u8 *token;
    u8 *top;

    if (overflow != 0) {
        goto setOverflow;
    }
    freeBytes = poolSize - poolUsed;
    top = (u8 *)poolBase + freeBytes;
    if (freeBytes - tokenCount * 4 < 8) {
        ok = 0;
    } else {
        poolUsed += 4;
        token = top - 4;
        if (token != NULL) {
            *(void **)token = Knife_Message_TerminateToken_vtable;
        }
        ok = 1;
        tokens[tokenCount] = (Token *)token;
        tokenCount += 1;
    }
    if (ok != 0) {
        goto clearState;
    }
setOverflow:
    overflow = 1;
clearState:
    textReader = NULL;
}

// Takes a PlainTextToken from the top of the pool and adds it to the token list; returns 0 when the pool has no room
static inline BOOL allocPlainTextToken(TextTokenizer *self, PlainTextToken **out) {
    u32 freeBytes = self->poolSize - self->poolUsed;
    u8 *top = (u8 *)self->poolBase + freeBytes;
    PlainTextToken *token;

    if (freeBytes - self->tokenCount * 4 < 0x18) {
        return 0;
    }
    self->poolUsed += 0x14;
    token = (PlainTextToken *)(top - 0x14);
    if (token != NULL) {
        token->vtbl = Knife_Message_PlainTextToken_vtable;
        token->text.clear();
        token->text.ces = 0;
        token->text.data = 0;
        token->text.size = 0;
        token->count = 0;
    }
    *out = token;
    self->tokens[self->tokenCount] = (Token *)token;
    self->tokenCount += 1;
    return 1;
}

// Copies the run into a PlainTextToken at the top of the pool; cancels the reader and sets the overflow flag when the
// pool has no room.
void TextTokenizer::onReadPlainText(const Text *text) {
    Text copy;
    PlainTextToken *token;

    copy.clear();
    token = NULL;
    if (!allocPlainTextToken(this, &token)) {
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
    BOOL ok;
    u32 freeBytes;
    u8 *token;
    u8 *top;

    freeBytes = poolSize - poolUsed;
    top = (u8 *)poolBase + freeBytes;
    if (freeBytes - tokenCount * 4 < 8) {
        ok = 0;
    } else {
        poolUsed += 4;
        token = top - 4;
        if (token != NULL) {
            *(void **)token = Knife_Message_NewLineToken_vtable;
        }
        ok = 1;
        tokens[tokenCount] = (Token *)token;
        tokenCount += 1;
    }
    if (ok != 0) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a wait token with the number of frames to the list; cancels the read when the pool is full.
void TextTokenizer::onReadWaitTag(s32 value) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_WaitTagToken_vtable, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a auto advance token with its value to the list; cancels the read when the pool is full.
void TextTokenizer::onReadAutoTag(s32 value) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_AutoTagToken_vtable, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a sync tag token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadSyncTag(void) {
    BOOL ok;
    u32 freeBytes;
    u8 *token;
    u8 *top;

    freeBytes = poolSize - poolUsed;
    top = (u8 *)poolBase + freeBytes;
    if (freeBytes - tokenCount * 4 < 8) {
        ok = 0;
    } else {
        poolUsed += 4;
        token = top - 4;
        if (token != NULL) {
            *(void **)token = Knife_Message_SyncTagToken_vtable;
        }
        ok = 1;
        tokens[tokenCount] = (Token *)token;
        tokenCount += 1;
    }
    if (ok != 0) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a next page token with its value to the list; cancels the read when the pool is full.
void TextTokenizer::onReadNextTag(u32 value) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_NextTagToken_vtable, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a select tag token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadSelectTag(void) {
    BOOL ok;
    u32 freeBytes;
    u8 *token;
    u8 *top;

    freeBytes = poolSize - poolUsed;
    top = (u8 *)poolBase + freeBytes;
    if (freeBytes - tokenCount * 4 < 8) {
        ok = 0;
    } else {
        poolUsed += 4;
        token = top - 4;
        if (token != NULL) {
            *(void **)token = Knife_Message_SelectTagToken_vtable;
        }
        ok = 1;
        tokens[tokenCount] = (Token *)token;
        tokenCount += 1;
    }
    if (ok != 0) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a sound token with the voice to the list; cancels the read when the pool is full.
void TextTokenizer::onReadTextSETag(Voice voice) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_TextSETagToken_vtable, &token)) {
        token->value = voice;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a picture token with the pictogram to the list; cancels the read when the pool is full.
void TextTokenizer::onReadPictTag(Pictogram pictogram) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_PictTagToken_vtable, &token)) {
        token->value = pictogram;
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
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_ButtonTagToken_vtable, &token)) {
        token->value = button;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a blank token with the width to the list; cancels the read when the pool is full.
void TextTokenizer::onReadBlankTag(s32 value) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_BlankTagToken_vtable, &token)) {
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
    BOOL ok;
    u32 freeBytes;
    u8 *token;
    u8 *top;

    freeBytes = poolSize - poolUsed;
    top = (u8 *)poolBase + freeBytes;
    if (freeBytes - tokenCount * 4 < 8) {
        ok = 0;
    } else {
        poolUsed += 4;
        token = top - 4;
        if (token != NULL) {
            *(void **)token = Knife_Message_CenterTagToken_vtable;
        }
        ok = 1;
        tokens[tokenCount] = (Token *)token;
        tokenCount += 1;
    }
    if (ok != 0) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a right alignment tag token to the list; cancels the read when the pool is full.
void TextTokenizer::onReadRightTag(void) {
    BOOL ok;
    u32 freeBytes;
    u8 *token;
    u8 *top;

    freeBytes = poolSize - poolUsed;
    top = (u8 *)poolBase + freeBytes;
    if (freeBytes - tokenCount * 4 < 8) {
        ok = 0;
    } else {
        poolUsed += 4;
        token = top - 4;
        if (token != NULL) {
            *(void **)token = Knife_Message_RightTagToken_vtable;
        }
        ok = 1;
        tokens[tokenCount] = (Token *)token;
        tokenCount += 1;
    }
    if (ok != 0) {
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a size token with the size to the list; cancels the read when the pool is full.
void TextTokenizer::onReadSizeTag(s32 value) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_SizeTagToken_vtable, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Adds a colour token with the colour to the list; cancels the read when the pool is full.
void TextTokenizer::onReadColorTag(ColorType color) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_ColorTagToken_vtable, &token)) {
        token->value = color;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

// Knife::Message::TextTokenizer::onReadRubyBeginTag: the ruby begin token (vtable word and a Text, 16 bytes) is allocated
// from the token pool (20 free bytes needed with its list entry) and receives a copy of the ruby text. When the pool has
// no room, or the copy fails, the reader is cancelled and the overflow flag is set.

static inline BOOL allocRubyToken(TextTokenizer *self, RubyBeginTagToken **out) {
    u32 freeBytes = self->poolSize - self->poolUsed;
    u8 *top = (u8 *)self->poolBase + freeBytes;
    RubyBeginTagToken *token;

    if (freeBytes - self->tokenCount * 4 < 0x14) {
        return 0;
    }
    self->poolUsed += sizeof(RubyBeginTagToken);
    token = (RubyBeginTagToken *)(top - sizeof(RubyBeginTagToken));
    if (token != NULL) {
        token->vtbl = Knife_Message_RubyBeginTagToken_vtable;
        token->text.clear();
        token->text.ces = NULL;
        token->text.data = NULL;
        token->text.size = 0;
    }
    *out = token;
    self->tokens[self->tokenCount] = (Token *)token;
    self->tokenCount += 1;
    return 1;
}

// Adds a ruby begin token with a copy of the ruby text to the list; cancels the read when the pool is full or the copy
// fails.
void TextTokenizer::onReadRubyBeginTag(const Text *text) {
    Text copy;
    RubyBeginTagToken *token;

    copy.clear();
    token = NULL;
    if (!allocRubyToken(this, &token)) {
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
    BOOL ok;
    u32 freeBytes;
    u8 *token;
    u8 *top;

    freeBytes = poolSize - poolUsed;
    top = (u8 *)poolBase + freeBytes;
    if (freeBytes - tokenCount * 4 < 8) {
        ok = 0;
    } else {
        poolUsed += 4;
        token = top - 4;
        if (token != NULL) {
            *(void **)token = Knife_Message_RubyEndTagToken_vtable;
        }
        ok = 1;
        tokens[tokenCount] = (Token *)token;
        tokenCount += 1;
    }
    if (ok != 0) {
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
    CopyBytes(data, src->data, src->size);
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
        tokens[i]->dtorSlot();
    }
    Mem_Set(poolBase, 0, poolSize);
    poolUsed = 0;
    tokenCount = 0;
}

}
}
