#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttags.h"
#include "knife/message/texttoken.h"

// Knife::Message::TextTokenizer::onReadRubyBeginTag: the ruby begin token (vtable word and a Text, 16 bytes) is allocated
// from the token pool (20 free bytes needed with its list entry) and receives a copy of the ruby text. When the pool has
// no room, or the copy fails, the reader is cancelled and the overflow flag is set.

namespace Knife {
namespace Message {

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

// TextTokenizer::onReadRubyBeginTag(Text const*) (0x0208f118)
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

}
}
