#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttags.h"
#include "knife/message/value_token.h"

namespace Knife {
namespace Message {

void TextTokenizer::onReadButtonTag(Button button) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_ButtonTagToken_vtable, &token)) {
        token->value = button;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

}
}
