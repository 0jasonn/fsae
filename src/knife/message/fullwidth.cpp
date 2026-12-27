#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/text_tokenizer.h"

// Knife::Message::convertToFullWidth, 0x0208fc84 to 0x0208fcf8: maps the printable ASCII characters to their full-width
// forms through a rodata table. Characters outside 0x20 to 0x7e are returned unchanged. The second overload converts a
// whole text with that mapping (the loop of Text::convert with the mapping in front of the destination scheme).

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

// convertToFullWidth(void*, unsigned long, ICharacterEncodingScheme const*, Text const*) (0x0208fca8): converts a text to
// another encoding with its ASCII characters widened; returns the bytes written (or needed when out is NULL)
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
