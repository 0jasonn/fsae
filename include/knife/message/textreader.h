#ifndef KNIFE_MESSAGE_TEXTREADER_H
#define KNIFE_MESSAGE_TEXTREADER_H

#include "engine/entity.h"
#include "knife/message/text_tokenizer.h"

// Text reader state (Knife::Message::TextReader). Only the fields the functions matched so far use are named.
typedef struct KnifeTextReader {
    void *vtbl;         // 0x00
    u8 unk_04;
    u8 unk_05;
    u8 unk_06;          // 0x06: set while a read is in progress, cancel asks for an end
    u8 unk_07;          // 0x07: set by cancel
    u8 unk_08;
    u8 unk_09[3];
    u32 unk_0c;
    u8 *paramPtr;       // 0x10: next parameter bytes
    s32 paramPos;       // 0x14: bytes of the parameters read so far
} KnifeTextReader;

// A tag parameter occupies one word followed by the 12-byte text value.
typedef struct KnifeTextReaderTagParam {
    s32 value;
    Knife::Message::Text text;
} KnifeTextReaderTagParam;

extern const s32 data_020de674[]; // parameter format by tag number

extern "C" {
void *Knife_Message_TextReader_dtor_TextReader_0a2408(void *self);
void Knife_Message_TextReader_readParams(void *self, s32 format, KnifeTextReaderTagParam *params);
void Knife_Message_TextReader_readParam_Str(void *self, void *out);
void Knife_Message_TextReader_readTag(KnifeTextReader *self, Knife::Message::TextTokenizer *listener);
void Knife_Message_TextReader_cleanup(void *self); // 0x020a260c
}

#endif
