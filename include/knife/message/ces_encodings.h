#ifndef KNIFE_MESSAGE_CES_ENCODINGS_H
#define KNIFE_MESSAGE_CES_ENCODINGS_H

// The character encoding schemes (Knife::Message::CES_...), ces.cpp. The generic getLength
// (ICharacterEncodingScheme) counts the characters through readFirstCharacter.

#include "types.h"
#include "knife/message/text_tokenizer.h"

namespace Knife {
namespace Message {

// Four-byte little-endian scheme (one character per 32-bit word)
class CES_UTF32LE : public ICharacterEncodingScheme {
public:
    virtual u32 readFirstCharacter(const void *data, u32 size, u32 *out) const;
    virtual u32 convert(void *out, u32 outSize, s32 character) const;
    virtual u32 getCharCount(const void *data, u32 size) const;
};

// Single-byte schemes: ASCII (up to 0x7f) and ISO-8859-1 (characters up to 0xff). Both read one byte per character.
class CES_ISO8859_1 : public ICharacterEncodingScheme {
public:
    virtual u32 readFirstCharacter(const void *data, u32 size, u32 *out) const;
    virtual u32 convert(void *out, u32 outSize, s32 character) const;
    virtual u32 getCharCount(const void *data, u32 size) const;
};

class CES_ASCII : public ICharacterEncodingScheme {
public:
    virtual u32 readFirstCharacter(const void *data, u32 size, u32 *out) const;
    virtual u32 convert(void *out, u32 outSize, s32 character) const;
    virtual u32 getCharCount(const void *data, u32 size) const;
};

// UTF-8, one to four bytes per character
class CES_UTF8 : public ICharacterEncodingScheme {
public:
    virtual u32 readFirstCharacter(const void *data, u32 size, u32 *out) const;
    virtual u32 convert(void *out, u32 outSize, s32 character) const;
};

// Two-byte little-endian scheme (UTF-16LE: surrogate pairs for the characters from 0x10000)
class CES_UTF16LE : public ICharacterEncodingScheme {
public:
    virtual u32 readFirstCharacter(const void *data, u32 size, u32 *out) const;
    virtual u32 convert(void *out, u32 outSize, s32 character) const;
};

}
}

// The scheme objects
extern "C" {
extern Knife::Message::CES_UTF8 cesObjectUtf8;
extern Knife::Message::CES_UTF16LE cesObjectUtf16Le; // the scheme of texts made from u16 strings
extern Knife::Message::CES_UTF32LE cesObjectUtf32Le;
}

#endif
