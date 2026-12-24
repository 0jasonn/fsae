#ifndef ENGINE_KNIFE_TOKENIZER_H
#define ENGINE_KNIFE_TOKENIZER_H

#include "types.h"

namespace Knife {
namespace Message {

// Knife::Message::Token: the token base. Slot 2 gives the number of analyzable parts, slot 5 analyzes one part.
class Token {
public:
    virtual void dtorSlot(void);
    virtual void deletingDtorSlot(void);
    virtual s32 getLength(void) const;
    virtual BOOL isEOL(void) const;
    virtual BOOL getText(void *out) const;
    virtual void analyze(void *analyzer, int index) const;
};

// Knife::Message::TextTokenizer: the token list starts at +0x20 and its count is at +0x24
class TextTokenizer {
public:
    u8 unk_00[0x20];
    Token **tokens;     // 0x20
    s32 tokenCount;     // 0x24
};

}
}

#endif
