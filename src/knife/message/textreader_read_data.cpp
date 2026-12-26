#include "engine/functions.h"
#include "knife/message/textreader.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttokenize.h"

// Reads a text: plain runs and tags (introduced by the character 0x7f) are passed to the listener. Returns the number
// of bytes consumed, or 0 if nothing was read or the read was ended early.
extern "C" BOOL Knife_Message_TextReader_readData(void *self, const Knife::Message::Text *text, void *listener) {
    KnifeTextReader *reader = (KnifeTextReader *)self;
    Knife::Message::TextTokenizer *tokenizer = (Knife::Message::TextTokenizer *)listener;
    Knife::Message::Text *remaining = (Knife::Message::Text *)&reader->remaining;
    Knife::Message::Text source;
    Knife::Message::Text word;
    u32 consumed;
    u32 ch;
    s32 result = 0;

    if (reader->reading != 0 || text == NULL || tokenizer == NULL) {
        return 0;
    }
    Knife_Message_TextReader_cleanup(self);
    source.data = remaining->data = text->data;
    reader->reading = 1;
    source.size = remaining->size = text->size;
    remaining->ces = text->ces;
    word.set(remaining->ces, NULL, 0);
    tokenizer->onBegin((Knife::Message::TextReader *)self, text);
    while (reader->terminated == 0 && reader->cancelled == 0 && remaining->size != 0) {
        ch = remaining->readFirstCharacter(&consumed);
        if (ch == 0) {
            break;
        }
        if (ch == 0x7f) {
            remaining->data = (u8 *)remaining->data + consumed;
            remaining->size -= consumed;
            if (word.data != NULL && word.size != 0) {
                tokenizer->onReadPlainText(&word);
                word.data = NULL;
                word.size = 0;
            }
            Knife_Message_TextReader_readTag(reader, tokenizer);
            if (reader->error != 0) {
                break;
            }
        } else {
            if (word.data == NULL) {
                word.data = remaining->data;
                word.size = 0;
            }
            remaining->data = (u8 *)remaining->data + consumed;
            remaining->size -= consumed;
            word.size += consumed;
        }
    }
    // The flags are passed on as they are stored (bool parameters).
    tokenizer->onEnd(*(bool *)&reader->error, *(bool *)&reader->cancelled);
    result = (u8 *)remaining->data - *(u8 **)&source.data;
    if (reader->error != 0) {
        result = 0;
    }
    Knife_Message_TextReader_cleanup(self);
    return result;
}
