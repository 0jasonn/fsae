#include "engine/functions.h"
#include "global.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/message_classes.h"
#include "knife/message/textreader.h"
#include "knife/message/textreader_readparam.h"

// Functions in this file (plain names from the debug build, C linkage; the first argument is the TextReader):
//   Knife_Message_TextReader_readParams (0x020a2978)

// TextReader::readParams(TagFormat, TextReader::Param*) (0x020a2978): reads the parameters of a tag as the format
// asks (0: none, 1: a u16, 2: a text, 3: a u16 and two texts); any other format sets the error flag at +5
extern "C" void Knife_Message_TextReader_readParams(void *self, s32 format, KnifeTextReaderTagParam *params) {
    switch (format) {
    case 0:
        break;
    case 1:
        params[0].value = Knife_Message_TextReader_readParam_U16(self);
        break;
    case 2:
        Knife_Message_TextReader_readParam_Str(self, &params[0].text);
        break;
    case 3:
        params[0].value = Knife_Message_TextReader_readParam_U16(self);
        Knife_Message_TextReader_readParam_Str(self, &params[1].text);
        Knife_Message_TextReader_readParam_Str(self, &params[2].text);
        break;
    default:
        ((KnifeTextReader *)self)->error = 1;
        break;
    }
}
