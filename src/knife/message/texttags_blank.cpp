#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttags.h"
#include "knife/message/value_token.h"

// Knife::Message::TextTokenizer tag handlers with one value: the token (vtable word and the value) is allocated from the
// pool, whose objects grow down from the top while the token pointer array grows up from the bottom. 12 free bytes are
// needed (8 for the token, 4 for its list entry). When the pool has no room the reader is cancelled and the overflow flag
// is set.

namespace Knife {
namespace Message {

// TextTokenizer::onReadBlankTag(long) (0x0208ed98)
void TextTokenizer::onReadBlankTag(s32 value) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_BlankTagToken_vtable, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

}
}
