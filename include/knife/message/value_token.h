#ifndef KNIFE_MESSAGE_VALUE_TOKEN_H
#define KNIFE_MESSAGE_VALUE_TOKEN_H

#include "types.h"
#include "knife/message/text_tokenizer.h"

namespace Knife {
namespace Message {

// Token of a tag with one value (WaitTagToken, SizeTagToken, ...: texttoken.h)
struct ValueToken {
    const void *vtbl; // 0x00
    s32 value;        // 0x04
};

// Allocates and links a value token with the given vtable; false when the pool is full.
static inline BOOL allocValueToken(TextTokenizer *self, const char *vtable, ValueToken **out) {
    u32 freeBytes = self->poolSize - self->poolUsed;
    u8 *top = (u8 *)self->poolBase + freeBytes;
    ValueToken *token;

    if (freeBytes - self->tokenCount * 4 < 12) {
        return 0;
    }
    self->poolUsed += sizeof(ValueToken);
    token = (ValueToken *)(top - sizeof(ValueToken));
    if (token != NULL) {
        token->vtbl = vtable;
        token->value = 0;
    }
    *out = token;
    self->tokens[self->tokenCount] = (Token *)token;
    self->tokenCount += 1;
    return 1;
}

}
}

#endif
