#ifndef KNIFE_MESSAGE_TEXTTOKENIZE_H
#define KNIFE_MESSAGE_TEXTTOKENIZE_H

#include "types.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/kmsgreader.h"

namespace Knife {
namespace Message {

// The localized text of a text id (124 bytes): the id, then one Text for each of the ten languages (filled by
// KMsgFileReader::convertTextHeaderToLocalizedText)
typedef struct LocalizedText {
    u32 textId;                     // 0x00
    Text texts[10];                 // 0x04: scheme, data and size of each language
} LocalizedText;

}
}

// Functions the tokenizer calls
extern "C" {
BOOL Knife_Message_KMsgFileReader_findLocalizedTextByTextID(Knife::Message::KMsgFileReader *self, u32 textId, void *out);
}

#endif
