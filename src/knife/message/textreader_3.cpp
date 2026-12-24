#include "engine/functions.h"
#include "global.h"
#include "knife/message/textreader.h"

// Functions in this file (original names from the debug build, or invented where marked):
//   TextReader::TextReader() (0x020a23bc, name invented: the debug build has none)

extern u8 data_0211ee30[]; // vtable of TextReader

// TextReader::TextReader() (0x020a23bc): sets the vtable, clears the text at +0x0c and resets the reader
extern "C" void *Knife_Message_TextReader_TextReader(void *self);
void *Knife_Message_TextReader_TextReader(void *self) {
    *(void **)self = data_0211ee30;
    ((Knife::Message::Text *)((u8 *)self + 0x0c))->clear();
    Knife_Message_TextReader_cleanup(self);
    return self;
}
