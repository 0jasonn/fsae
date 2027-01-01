#include "engine/functions.h"
#include "knife/message/texttags.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttokenize.h"
#include "knife/message/ces_encodings.h"

// The character encoding schemes of the message text (UTF-32LE, UTF-16LE, UTF-8, ISO 8859-1 and ASCII) and what the
// texts do with them: the default scheme of a language, full-width forms of the ASCII characters, and numbers as text
// with the digit grouping of the language.

// Full-width forms of the characters 0x20 to 0x7f, with a zero behind them. Most are U+FF00 plus the character less
// 0x20; the space, the quotation marks and 0x7f (the yen sign) have other forms.
static const u16 fullWidthFormTable[] = {
    0x3000, 0xff01, 0x201d, 0xff03, 0xff04, 0xff05, 0xff06, 0x2019,
    0xff08, 0xff09, 0xff0a, 0xff0b, 0xff0c, 0xff0d, 0xff0e, 0xff0f,
    0xff10, 0xff11, 0xff12, 0xff13, 0xff14, 0xff15, 0xff16, 0xff17,
    0xff18, 0xff19, 0xff1a, 0xff1b, 0xff1c, 0xff1d, 0xff1e, 0xff1f,
    0xff20, 0xff21, 0xff22, 0xff23, 0xff24, 0xff25, 0xff26, 0xff27,
    0xff28, 0xff29, 0xff2a, 0xff2b, 0xff2c, 0xff2d, 0xff2e, 0xff2f,
    0xff30, 0xff31, 0xff32, 0xff33, 0xff34, 0xff35, 0xff36, 0xff37,
    0xff38, 0xff39, 0xff3a, 0xff3b, 0xff3c, 0xff3d, 0xff3e, 0xff3f,
    0x2018, 0xff41, 0xff42, 0xff43, 0xff44, 0xff45, 0xff46, 0xff47,
    0xff48, 0xff49, 0xff4a, 0xff4b, 0xff4c, 0xff4d, 0xff4e, 0xff4f,
    0xff50, 0xff51, 0xff52, 0xff53, 0xff54, 0xff55, 0xff56, 0xff57,
    0xff58, 0xff59, 0xff5a, 0xff5b, 0xff5c, 0xff5d, 0xff5e, 0xffe5,
    0,
};

// The scheme objects. No code uses the first two.
static Knife::Message::CES_ASCII cesObjectAscii;
static Knife::Message::CES_ISO8859_1 cesObjectIso8859_1;
static Knife::Message::CES_UTF8 cesObjectUtf8;
Knife::Message::CES_UTF16LE cesObjectUtf16Le;

namespace Knife {
namespace Message {

// ICharacterEncodingScheme::getLength(void const*, unsigned long) const (0x0208fb94): counts the characters of the data
u32 ICharacterEncodingScheme::getLength(const void *data, u32 size) const {
    u32 consumed;
    u32 count;
    u32 next;

    if (data == NULL) {
        return 0;
    }
    count = 0;
    next = readFirstCharacter(data, size, &consumed);
    while (next != 0) {
        data = (const u8 *)data + consumed;
        size -= consumed;
        count += 1;
        next = readFirstCharacter(data, size, &consumed);
    }
    return count;
}

// getDefaultCES(Language) (0x0208fc14): returns the scheme of the language, NULL outside 0 to 9
const ICharacterEncodingScheme *getDefaultCES(Language language) {
    const ICharacterEncodingScheme *schemes[] = {
        &cesObjectUtf16Le, &cesObjectUtf8, &cesObjectUtf8, &cesObjectUtf8, &cesObjectUtf8,
        &cesObjectUtf8,    &cesObjectUtf8, &cesObjectUtf8, &cesObjectUtf8, &cesObjectUtf8,
    };

    if (language < 0 || language >= 10) {
        return NULL;
    }
    return schemes[language];
}

}
}

static Knife::Message::CES_UTF32LE cesObjectUtf32Le;

// Getter of the static scheme at cesObjectUtf16Le (0x0208fc6c)
void *Knife_Message_getCESObject_021770b4(void) {
    return &cesObjectUtf16Le;
}

// Getter of the static scheme at cesObjectUtf32Le (0x0208fc78)
void *Knife_Message_getCESObject_021770b8(void) {
    return &cesObjectUtf32Le;
}

namespace Knife {
namespace Message {

// Returns the full width form of a printable ASCII character (0x20 to 0x7e); other values are returned as they are.
s32 convertToFullWidth(s32 character) {
    u32 index;

    if (character >= 0x7f) {
        return character;
    }
    if (character >= 0x20) {
        index = character - 0x20;
        return fullWidthFormTable[index];
    }
    return character;
}

// convertToFullWidth(void*, unsigned long, ICharacterEncodingScheme const*, Text const*) (0x0208fca8): converts a text
// to another encoding with its ASCII characters widened; returns the bytes written (or needed when out is NULL)
u32 convertToFullWidth(void *out, u32 outSize, const ICharacterEncodingScheme *dstCes, const Text *text) {
    u32 total;
    u32 written;
    u32 character;
    if (dstCes == NULL || text == NULL || text->data == NULL || text->ces == NULL) {
        return 0;
    }
    Text reader;
    reader.setFields(text->data, text->ces, text->size);
    total = 0;
    while (1) {
        character = reader.readFirstCharacterAndStep(NULL);
        written = dstCes->convert(out, outSize, convertToFullWidth(character));
        if (written == 0) {
            break;
        }
        if (out != NULL) {
            out = (u8 *)out + written;
            outSize -= written;
        }
        total += written;
    }
    return total;
}

}
}

using namespace Knife::Message;

// Knife::Message::localizeValue(void *, unsigned long, const ICharacterEncodingScheme *, Language, int) (0x0208fd50):
// writes a number as text in the given encoding, with the language's group separator. The digits are built backwards as
// UTF-32 characters; Japanese (language 0) gets full-width ones.
u32 Knife_Message_localizeValue(void *out, u32 outSize, const ICharacterEncodingScheme *ces, Language language,
                                s32 value) {
    u32 digits[32];
    Text text;

    u32 *digit = &digits[31];
    bool negative = value < 0;
    if (negative) {
        value *= -1;
    }
    u32 separator = Knife_Message_getGroupSeparator(language, value);
    s32 groupSize = Knife_Message_getGroupSize(language, value);

    if (value == 0) {
        *digit = '0';
        digit--;
    } else {
        for (int i = 0; value > 0; i++) {
            if (i % groupSize == 0 && i != 0 && separator != 0) {
                *digit = separator;
                digit--;
            }
            *digit = '0' + value % 10;
            digit--;
            value /= 10;
        }
        if (negative) {
            *digit = '-';
            digit--;
        }
    }

    text.clear();
    digit++;
    text.ces = (ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b8();
    text.data = digit;
    text.size = (u32)((u8 *)&digits[32] - (u8 *)digit);
    if (language == 0) {
        return convertToFullWidth(out, outSize, ces, &text);
    }
    return text.convert(out, outSize, ces);
}

namespace Knife {
namespace Message {

// getGrammaticalNumber(Language, int) (0x0208fea4): 0 for the singular, 1 for the plural. Language 0 has no number.
s32 getGrammaticalNumber(Language language, int value) {
    switch (language) {
    case 0:
        return 0;
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    case 9:
        if (value == 1 || value == -1) {
            return 0;
        }
        return 1;
    case 4:
    case 5:
        if (value >= -1 && value <= 1) {
            return 0;
        }
        return 1;
    default:
        return 0;
    }
}

}
}

// Separator between digit groups for a language and value (0x0208ff18), 0 for none (unnamed in the debug build)
s32 Knife_Message_getGroupSeparator(s32 language, s32 value) {
    switch (language) {
    case 0:
        return 0;
    case 1:
    case 2:
        return ',';
    case 3:
        return ' ';
    case 4:
    case 5:
        return ' ';
    case 6:
    case 7:
        if (value < 10000) {
            return 0;
        }
        return ' ';
    case 8:
        if (value < 10000) {
            return 0;
        }
        return '.';
    case 9:
        if (value < 10000) {
            return 0;
        }
        return ' ';
    default:
        return 0;
    }
}

// Digits per group (0x0208ffb4): always 3 (unnamed in the debug build)
s32 Knife_Message_getGroupSize(s32 language, s32 value) {
    return 3;
}

namespace Knife {
namespace Message {

// Writes character to out as one UTF-32 unit. Returns 1 (the other encodings return the byte count), or 0 when out is
// NULL or shorter than 4 bytes.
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

// Returns the first character of data and sets *out to its 4 bytes; 0 for both when data is NULL or too short.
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

// CES_UTF16LE::readFirstCharacter(void const*, unsigned long, unsigned long*) const (0x020900b4): reads one UTF-16
// unit, or a surrogate pair. Stores the number of bytes read in *out (0 when nothing valid was read) and returns the
// character.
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

// Writes character to out as one byte. Returns 1, or 0 when out is NULL or too small or the character is 0x100 or more.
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

// Returns the first byte of data as the character and sets *out to 1; 0 for both when data is NULL or empty.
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

// Writes character to out as one byte. Returns 1, or 0 when out is NULL or too small or the character is 0x80 or more.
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

// CES_ASCII::readFirstCharacter: reads one byte and returns it sign-extended, with 1 in *out (0 when there is none).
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
