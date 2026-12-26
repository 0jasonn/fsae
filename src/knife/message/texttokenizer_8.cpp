#include "engine/functions.h"
#include "knife/message/texttoken.h"
#include "knife/message/texttags.h"
#include "knife/message/text_tokenizer.h"

namespace Knife {
namespace Message {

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

}
}
