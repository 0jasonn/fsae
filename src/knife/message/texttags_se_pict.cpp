#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttags.h"
#include "knife/message/value_token.h"

namespace Knife {
namespace Message {

void TextTokenizer::onReadTextSETag(Voice voice) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_TextSETagToken_vtable, &token)) {
        token->value = voice;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

void TextTokenizer::onReadPictTag(Pictogram pictogram) {
    ValueToken *token = NULL;

    if (allocValueToken(this, Knife_Message_PictTagToken_vtable, &token)) {
        token->value = pictogram;
        return;
    }
    Knife_Message_TextReader_cancel(textReader);
    overflow = 1;
}

}
}
