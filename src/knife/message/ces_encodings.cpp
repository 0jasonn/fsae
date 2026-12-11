#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/ces_utf8.h"

// ces_encodings.cpp: 0x0208ffbc .. 0x020904b0, 13 functions. Address -> name:
//   0x0208ffbc CES_UTF32LE::convert, 0x0208ffdc CES_UTF32LE::getCharCount,
//   0x0208ffec CES_UTF32LE::readFirstCharacter, 0x0209003c CES_UTF16LE::convert,
//   0x020900b4 CES_UTF16LE::readFirstCharacter, 0x02090164 CES_UTF8::convert,
//   0x02090290 CES_UTF8::readFirstCharacter, 0x02090398 CES_ISO8859_1::convert,
//   0x020903c4 CES_ISO8859_1::getCharCount, 0x020903d4 CES_ISO8859_1::readFirstCharacter,
//   0x02090424 CES_ASCII::convert, 0x02090450 CES_ASCII::getCharCount, 0x02090460 CES_ASCII::readFirstCharacter

// Knife::Message::CES_UTF32LE, 0x0208ffbc to 0x0209003c: one 32-bit word per character. convert stores the word,
// getCharCount is the size in words, readFirstCharacter reads the first word.

namespace Knife {
namespace Message {

// CES_UTF32LE::convert(void*, unsigned long, int) const (0x0208ffbc)
u32 CES_UTF32LE::convert(void *out, u32 outSize, s32 character) const {
    if (out == NULL) {
        return 0;
    }
    if (outSize < 4) {
        return 0;
    }
    *(u32 *)out = (u32)character;
    return 1;
}

// CES_UTF32LE::getCharCount(void const*, unsigned long) const (0x0208ffdc, vtable slot 3)
u32 CES_UTF32LE::getCharCount(const void *data, u32 size) const {
    if (data == NULL) {
        return 0;
    }
    return size >> 2;
}

// CES_UTF32LE::readFirstCharacter(void const*, unsigned long, unsigned long*) const (0x0208ffec)
u32 CES_UTF32LE::readFirstCharacter(const void *data, u32 size, u32 *out) const {
    u32 local;

    if (out == NULL) {
        out = &local;
    }
    *out = 0;
    if (data == NULL || size < 4) {
        return 0;
    }
    *out = 4;
    return *(const u32 *)data;
}

// CES_UTF16LE::convert(void*, unsigned long, int) const (0x0209003c): one unit for the characters below 0x10000, a
// surrogate pair above
u32 CES_UTF16LE::convert(void *out, u32 outSize, s32 character) const {
    u16 *units;
    s32 plane;

    if (out == NULL) {
        return 0;
    }
    if (character >= 0 && character < 0x10000) {
        if (outSize < 2) {
            return 0;
        }
        *(u16 *)out = (u16)character;
        return 2;
    }
    if (outSize < 4) {
        return 0;
    }
    units = (u16 *)out;
    plane = ((character & 0x1f0000) >> 16) - 1;
    units[0] = (u16)(0xd800 | (plane << 6) | ((character & 0xfc00) >> 10));
    units[1] = (u16)(0xdc00 | (character & 0x3ff));
    return 4;
}

}
}

namespace Knife {
namespace Message {

// CES_UTF16LE::readFirstCharacter(void const*, unsigned long, unsigned long*) const (0x020900b4): reads one UTF-16 unit,
// or a surrogate pair. Stores the number of bytes read in *out (0 when nothing valid was read) and returns the character.
u32 CES_UTF16LE::readFirstCharacter(const void *data, u32 size, u32 *out) const {
    u32 skipped;
    const u16 *units;
    int highUnit;
    int lowUnit;
    int plane;
    int middleByte;

    if (out == NULL) {
        out = &skipped;
    }
    *out = 0;
    if (data == NULL) {
        return 0;
    }
    if (size < 2) {
        return 0;
    }
    units = (const u16 *)data;
    highUnit = units[0];
    if ((highUnit & 0xfc00) == 0xd800) {
        if (size < 4) {
            return 0;
        }
        lowUnit = units[1];
        if ((lowUnit & 0xfc00) != 0xdc00) {
            return 0;
        }
        *out = 4;
        plane = ((highUnit & 0x3c0) >> 6) + 1;
        middleByte = ((highUnit & 0x3f) << 2) | ((lowUnit & 0x300) >> 8);
        return (plane << 16) | (middleByte << 8) | (lowUnit & 0xff);
    }
    *out = 2;
    return highUnit;
}

}
}

// Knife::Message::CES_UTF8::convert (0x02090164) and readFirstCharacter (0x02090290): UTF-8 encoding of one character
// (1 to 4 bytes, the ranges are the code points below 0x80, 0x800, 0x10000 and 0x200000) and decoding of the first one.

namespace Knife {
namespace Message {

// CES_UTF8::convert(void*, unsigned long, int) const (0x02090164): writes the character, FALSE (0) when the output is
// NULL, the character is out of range or the buffer is too small; otherwise the number of bytes written
u32 CES_UTF8::convert(void *out, u32 outSize, s32 character) const {
    u8 *bytes;

    if (out == NULL) {
        return 0;
    }
    bytes = (u8 *)out;
    if (character >= 0 && character < 0x80) {
        if (outSize < 1) {
            return 0;
        }
        bytes[0] = (u8)character;
        return 1;
    }
    if (character >= 0x80 && character < 0x800) {
        if (outSize < 2) {
            return 0;
        }
        bytes[0] = (u8)(((character & 0x7c0) >> 6) | 0xc0);
        bytes[1] = (u8)((character & 0x3f) | 0x80);
        return 2;
    }
    if (character >= 0x800 && character < 0x10000) {
        if (outSize < 3) {
            return 0;
        }
        bytes[0] = (u8)(((character & 0xf000) >> 12) | 0xe0);
        bytes[1] = (u8)(((character & 0xfc0) >> 6) | 0x80);
        bytes[2] = (u8)((character & 0x3f) | 0x80);
        return 3;
    }
    if (character >= 0x10000 && character < 0x200000) {
        if (outSize < 4) {
            return 0;
        }
        bytes[0] = (u8)(((character & 0x1c0000) >> 18) | 0xf0);
        bytes[1] = (u8)(((character & 0x3f000) >> 12) | 0x80);
        bytes[2] = (u8)(((character & 0xfc0) >> 6) | 0x80);
        bytes[3] = (u8)((character & 0x3f) | 0x80);
        return 4;
    }
    return 0;
}

// CES_UTF8::readFirstCharacter(void const*, unsigned long, unsigned long*) const (0x02090290): the code point of the
// first character and its length in *out (0 when there is none)
u32 CES_UTF8::readFirstCharacter(const void *data, u32 size, u32 *out) const {
    const u8 *bytes;
    u32 local;

    if (out == NULL) {
        out = &local;
    }
    *out = 0;
    if (data == NULL) {
        return 0;
    }
    bytes = (const u8 *)data;
    if (size >= 1 && bytes[0] < 0x80) {
        *out = 1;
        return bytes[0];
    }
    if (size >= 2 && (bytes[0] & 0xe0) == 0xc0) {
        *out = 2;
        return ((bytes[0] & 0x1f) << 6) | (bytes[1] & 0x3f);
    }
    if (size >= 3 && (bytes[0] & 0xf0) == 0xe0) {
        *out = 3;
        return ((bytes[0] & 0x0f) << 12) | ((bytes[1] & 0x3f) << 6) | (bytes[2] & 0x3f);
    }
    if (size >= 4 && (bytes[0] & 0xf8) == 0xf0) {
        *out = 4;
        return ((bytes[0] & 0x07) << 18) | ((bytes[1] & 0x3f) << 12) | ((bytes[2] & 0x3f) << 6) | (bytes[3] & 0x3f);
    }
    return 0;
}

}
}

// Knife::Message::CES_ISO8859_1 and CES_ASCII, 0x02090398 to 0x020904b0: convert writes one byte, readFirstCharacter reads
// one byte, getLength is the byte count (0 without data). The ASCII reader returns the byte sign-extended.

namespace Knife {
namespace Message {

// CES_ISO8859_1::convert(void*, unsigned long, int) const (0x02090398)
u32 CES_ISO8859_1::convert(void *out, u32 outSize, s32 character) const {
    if (out == NULL) {
        return 0;
    }
    if ((u32)character >= 0x100) {
        return 0;
    }
    if (outSize < 1) {
        return 0;
    }
    *(u8 *)out = (u8)character;
    return 1;
}

// CES_ISO8859_1::getCharCount(void const*, unsigned long) const (0x020903c4, vtable slot 3): one character per byte
u32 CES_ISO8859_1::getCharCount(const void *data, u32 size) const {
    if (data == NULL) {
        return 0;
    }
    return size;
}

// CES_ISO8859_1::readFirstCharacter(void const*, unsigned long, unsigned long*) const (0x020903d4)
u32 CES_ISO8859_1::readFirstCharacter(const void *data, u32 size, u32 *out) const {
    u32 local;

    if (out == NULL) {
        out = &local;
    }
    *out = 0;
    if (data == NULL || size < 1) {
        return 0;
    }
    *out = 1;
    return *(const u8 *)data;
}

// CES_ASCII::convert(void*, unsigned long, int) const (0x02090424)
u32 CES_ASCII::convert(void *out, u32 outSize, s32 character) const {
    if (out == NULL) {
        return 0;
    }
    if ((u32)character >= 0x80) {
        return 0;
    }
    if (outSize < 1) {
        return 0;
    }
    *(u8 *)out = (u8)character;
    return 1;
}

// CES_ASCII::getCharCount(void const*, unsigned long) const (0x02090450, vtable slot 3)
u32 CES_ASCII::getCharCount(const void *data, u32 size) const {
    if (data == NULL) {
        return 0;
    }
    return size;
}

// CES_ASCII::readFirstCharacter(void const*, unsigned long, unsigned long*) const (0x02090460)
u32 CES_ASCII::readFirstCharacter(const void *data, u32 size, u32 *out) const {
    u32 local;

    if (out == NULL) {
        out = &local;
    }
    *out = 0;
    if (data == NULL || size < 1) {
        return 0;
    }
    *out = 1;
    return *(const s8 *)data;
}

}
}
