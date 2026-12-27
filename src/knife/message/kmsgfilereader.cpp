#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/kmsgreader.h"
#include "knife/message/kmsgfilereader_api.h"

// KMsgFileReader base dtor (0x0208e1a4): restores the KMsgFileReader vtable, finalizes the reader and returns it.
// Kept as a plain extern "C" function (see the note in matching_tips on dtors).
extern "C" Knife::Message::KMsgFileReader *Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1a4(Knife::Message::KMsgFileReader *self);
Knife::Message::KMsgFileReader *Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1a4(Knife::Message::KMsgFileReader *self) {
    self->vtbl = Knife_Message_KMsgFileReader_vtable;
    self->finalize();
    return self;
}

// Knife::Message::KMsgFileReader dtors, 0x0208e1c4 to 0x0208e20c. The deleting dtor frees the block.

// KMsgFileReader::~KMsgFileReader, non-deleting dtor (0x0208e1c4): sets the vtable and finalizes
extern "C" void *gz_Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1c4(void *self);
void *gz_Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1c4(void *selfv) {
    Knife::Message::KMsgFileReader *self = (Knife::Message::KMsgFileReader *)selfv;
    self->vtbl = Knife_Message_KMsgFileReader_vtable;
    self->finalize();
    return self;
}

// KMsgFileReader::~KMsgFileReader, deleting dtor (0x0208e1e4): as above, then frees the block
void *gz_Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1e4(void *selfv) {
    Knife::Message::KMsgFileReader *self = (Knife::Message::KMsgFileReader *)selfv;
    self->vtbl = Knife_Message_KMsgFileReader_vtable;
    self->finalize();
    operator delete(self);
    return self;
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

// Knife::Message::KMsgFileReader::finalize, 0x0208e294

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

// Knife::Message::KMsgFileReader::convertTextHeaderToLocalizedText (0x0208e2dc): copies the id of a text header and, for
// each of its ten language entries, the default character encoding, the data address and the size.
// getDefaultCES is a C++ function (src/knife/message/ces.cpp); declared here without engine/text_tokenizer.h, whose
// TextTokenizer clashes with engine/kmsgreader.h.
namespace Knife {
namespace Message {
enum Language { LANGUAGE_COUNT_ = 10 };
class ICharacterEncodingScheme;
const ICharacterEncodingScheme *getDefaultCES(Language language);
}
}
extern "C" void *Knife_Message_KMsgFileReader_offsetToAddress(Knife::Message::KMsgFileReader *self, u32 offset);
extern "C" void Knife_Message_KMsgFileReader_convertTextHeaderToLocalizedText(Knife::Message::KMsgFileReader *self, void *dst, const void *header);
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
