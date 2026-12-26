#include "engine/functions.h"
#include "global.h"
#include "knife/message/textreader.h"

// Functions in this file (original names from the debug build):
//   TextReader::cancel() (0x020a25f8), cleanup() (0x020a260c)



// TextReader::cancel() (0x020a25f8): asks the read to end, once it is in progress
extern "C" void Knife_Message_TextReader_cancel(void *self);
void Knife_Message_TextReader_cancel(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    if (reader->reading != 0) {
        reader->cancelled = 1;
    }
}

// TextReader::cleanup() (0x020a260c): clears the read state
void Knife_Message_TextReader_cleanup(void *self) {
    KnifeTextReader *reader = (KnifeTextReader *)self;

    reader->terminated = 0;
    reader->error = 0;
    reader->reading = 0;
    reader->cancelled = 0;
    reader->insideRuby = 0;
    reader->remaining = 0;
    reader->paramPtr = NULL;
    reader->paramPos = 0;
}
