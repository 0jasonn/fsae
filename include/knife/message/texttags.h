#ifndef KNIFE_MESSAGE_TEXTTAGS_H
#define KNIFE_MESSAGE_TEXTTAGS_H

#include "types.h"
#include "knife/message/text_tokenizer.h"

// Functions the TextTokenizer tag handlers call.

extern "C" {
// Message formatting (0x0208fd50, ces.cpp; plain name in symbols.txt, so C linkage)
u32 Knife_Message_localizeValue(void *out, u32 outSize, const Knife::Message::ICharacterEncodingScheme *ces,
                                Knife::Message::Language language, s32 value);
void *Knife_Message_getCESObject_021770b4(void); // ces.cpp (0x0208fc6c)
void *Knife_Message_getCESObject_021770b8(void); // ces.cpp, the UTF-32 scheme
s32 Knife_Message_getGroupSeparator(s32 language, s32 value); // ces.cpp (0x0208ff18)
s32 Knife_Message_getGroupSize(s32 language, s32 value);      // ces.cpp (0x0208ffb4)
void Knife_Message_TextReader_cancel(void *self);   // 0x020a25f8: TextReader::cancel (plain name, self first)
BOOL Knife_Message_TextTokenizer_duplicateText(void *self, Knife::Message::Text *dst, const Knife::Message::Text *src); // 0x0208f2a8
}

namespace Knife {
namespace Message {

// Singular or plural form of a number in a language (0x0208fea4, ces.cpp): 0 singular, 1 plural
s32 getGrammaticalNumber(Language language, int value);

}
}

#endif
