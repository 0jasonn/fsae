#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/kmsgreader.h"
#include "knife/message/text_tokenizer.h"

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
