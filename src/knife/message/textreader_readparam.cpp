#include "engine/functions.h"
#include "global.h"
#include "knife/message/textreader.h"

// Functions in this file (original names from the debug build):
//   Knife::Message::TextReader::readParam_U16() (0x020a29e8)

// TextReader::readParam_U16() (0x020a29e8): reads the next 16-bit parameter, or 0 and the error flag once none is left
extern "C" u16 Knife_Message_TextReader_readParam_U16(void *a) {
    KnifeTextReader *reader = (KnifeTextReader *)a;
    u16 value;

    if ((u32)reader->paramPos < 2 || reader->error != 0) {
        reader->error = 1;
        return 0;
    }
    value = *(u16 *)reader->paramPtr;
    reader->paramPtr += 2;
    reader->paramPos = reader->paramPos + 2;
    return value;
}
