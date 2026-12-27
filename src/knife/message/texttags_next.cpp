#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttags.h"
#include "knife/message/value_token.h"

namespace Knife {
namespace Message {

void TextTokenizer::onReadNextTag(u32 value) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_NextTagToken_vtable, &token)) {
        token->value = value;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

}
}
