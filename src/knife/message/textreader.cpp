#include "engine/functions.h"
#include "global.h"
#include "knife/message/textreader.h"

// Functions in this file (original names from the debug build):
//   TextReader::~TextReader() (0x020a23e8, base, and 0x020a2408, deleting)



// TextReader::~TextReader() (0x020a23e8): sets the vtable, cleans up and returns the object
extern "C" void *Knife_Message_TextReader_dtor_TextReader_0a23e8(void *self);
void *Knife_Message_TextReader_dtor_TextReader_0a23e8(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    reader->vtbl = Knife_Message_TextReader_vtable;
    Knife_Message_TextReader_cleanup(reader);
    return reader;
}

// TextReader::~TextReader() (0x020a2408): the deleting destructor, as 0x020a23e8 and then operator delete
void *Knife_Message_TextReader_dtor_TextReader_0a2408(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    reader->vtbl = Knife_Message_TextReader_vtable;
    Knife_Message_TextReader_cleanup(reader);
    operator delete(reader);
    return reader;
}
