#include "engine/functions.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/texttags.h"
#include "global.h"
#include "types.h"
#include "knife/message/texttokenize.h"

// Number formatting of the messages. Address -> name:
//   0x0208fd50 localizeValue, 0x0208fea4 getGrammaticalNumber, 0x0208ff18 the group separator of a language and value,
//   0x0208ffb4 the digits per group, always 3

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
