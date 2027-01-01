#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/kmsgreader.h"

// Knife::Message::KMsgFileReader, the reader of the message file (KMSG): opening and closing, the binary search of a
// text header and its conversion to the texts of the ten languages.

// Constructor: sets the vtable and clears the fields. Returns self.
Knife::Message::KMsgFileReader *Knife_Message_KMsgFileReader_KMsgFileReader(Knife::Message::KMsgFileReader *self) {
    *(void **)self = &_ZTVN5Knife7Message14KMsgFileReaderE[2];
    self->finalize();
    return self;
}

namespace Knife {
namespace Message {

// Destructor: closes the file.
void *KMsgFileReader::dtor(void) {
    *(void **)this = &_ZTVN5Knife7Message14KMsgFileReaderE[2];
    finalize();
    return this;
}

// Deleting destructor: closes the file and frees the object.
void *KMsgFileReader::deletingDtor(void) {
    *(void **)this = &_ZTVN5Knife7Message14KMsgFileReaderE[2];
    finalize();
    operator delete(this);
    return this;
}

}
}

// Knife::Message::KMsgFileReader::initialize (0x0208e20c): accepts a KMSG header with version 1.
BOOL Knife_Message_KMsgFileReader_initialize(void *self, const void *data, u32 size) {
    Knife::Message::KMsgFileReader *reader;
    Knife::Message::KMsgFileHeader *header;

    reader = (Knife::Message::KMsgFileReader *)self;
    header = (Knife::Message::KMsgFileHeader *)data;
    reader->finalize();
    if (header == NULL || size < sizeof(Knife::Message::KMsgFileHeader)) {
        return FALSE;
    }
    reader->data = header;
    reader->body = (Knife::Message::TextHeader *)(header + 1);
    reader->size = size;
    if (reader->data->signature != 0x47534d4b) { // "KMSG"
        reader->finalize();
        return FALSE;
    }
    if (reader->data->version != 1 || reader->data->minorVersion != 0) {
        reader->finalize();
        return FALSE;
    }
    return TRUE;
}

namespace Knife {
namespace Message {

// KMsgFileReader::finalize (0x0208e294): clears the data pointer, the body pointer and the size
void KMsgFileReader::finalize(void) {
    data = NULL;
    body = NULL;
    size = 0;
}

}
}

// Knife::Message::KMsgFileReader::findLocalizedTextByTextID (0x0208e2a8): finds the header of a text id and converts it
// to the localized text. Returns FALSE when the header is missing or the output is NULL.
extern "C" BOOL Knife_Message_KMsgFileReader_findLocalizedTextByTextID(Knife::Message::KMsgFileReader *self, u32 textId, void *out);
extern "C" void Knife_Message_KMsgFileReader_convertTextHeaderToLocalizedText(Knife::Message::KMsgFileReader *self, void *out, const void *header);
BOOL Knife_Message_KMsgFileReader_findLocalizedTextByTextID(Knife::Message::KMsgFileReader *self, u32 textId, void *out) {
    const Knife::Message::TextHeader *header;

    header = self->findTextHeaderByTextID(textId);
    if (header == NULL || out == NULL) {
        return FALSE;
    }
    Knife_Message_KMsgFileReader_convertTextHeaderToLocalizedText(self, out, header);
    return TRUE;
}

// getDefaultCES is a C++ function (src/knife/message/ces.cpp); declared here, this file does not
// include knife/message/text_tokenizer.h.
namespace Knife {
namespace Message {
enum Language { LANGUAGE_COUNT_ = 10 };
class ICharacterEncodingScheme;
const ICharacterEncodingScheme *getDefaultCES(Language language);
}
}
extern "C" void Knife_Message_KMsgFileReader_convertTextHeaderToLocalizedText(Knife::Message::KMsgFileReader *self, void *dst, const void *header);
// Converts a text header of the file to a localized text: copies the id and, for each of the ten languages, sets the
// character encoding, the data address and the size.
void Knife_Message_KMsgFileReader_convertTextHeaderToLocalizedText(Knife::Message::KMsgFileReader *self, void *dst, const void *header) {
    s32 i;
    u8 *out;
    const Knife::Message::TextHeader *in;
    u8 *entry;

    out = (u8 *)dst;
    in = (const Knife::Message::TextHeader *)header;
    *(u32 *)out = in->id;
    for (i = 0; i < 10; i++) {
        entry = out + i * 12;
        *(void **)(entry + 0x4) = (void *)Knife::Message::getDefaultCES((Knife::Message::Language)i);
        *(void **)(entry + 0x8) = Knife_Message_KMsgFileReader_offsetToAddress(self, in->languages[i].offset);
        *(u32 *)(entry + 0xc) = in->languages[i].size;
    }
}

namespace Knife {
namespace Message {

// Binary search of the text headers, which are sorted by id; returns the header of the id, or 0.
const TextHeader *KMsgFileReader::findTextHeaderByTextID(u32 id) const {
    int lo = 0;
    int hi = data->textCount - 1;
    int mid = (lo + hi) / 2;

    while (lo <= hi) {
        if (id == body[mid].id) return &body[mid];
        if (id < body[mid].id) hi = mid - 1;
        else lo = mid + 1;
        mid = (lo + hi) / 2;
    }
    return 0;
}

}
}

// Returns the address of an offset in the file data; offset 0 gives NULL.
void *Knife_Message_KMsgFileReader_offsetToAddress(Knife::Message::KMsgFileReader *self, u32 offset) {
    if (offset == 0) {
        return NULL;
    }
    return (u8 *)self->data + offset;
}
