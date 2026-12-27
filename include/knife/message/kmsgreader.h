#ifndef KNIFE_MESSAGE_KMSGREADER_H
#define KNIFE_MESSAGE_KMSGREADER_H

#include "types.h"

// Knife::Message::KMsgFileReader (vtable Knife_Message_KMsgFileReader_vtable): reads a KMSG text file. The three pointer words after the
// vtable are cleared by finalize.
namespace Knife {
namespace Message {

struct TextHeader {
    u32 id;
    struct LanguageEntry {
        u32 offset;
        u32 size;
    } languages[10];
};

// Header of a message file (0x10 bytes); the text headers follow, sorted by id
struct KMsgFileHeader {
    u32 signature;    // 0x00: "KMSG"
    u16 version;      // 0x04: 1
    u16 minorVersion; // 0x06: 0
    u32 textCount;    // 0x08
    u32 unk_0c;
};

class KMsgFileReader {
public:
    void finalize(void);
    const TextHeader *findTextHeaderByTextID(u32 id) const;

    void *vtbl;         // 0x00
    KMsgFileHeader *data; // 0x04: the file data, NULL when not open
    TextHeader *body;     // 0x08: the text headers, set by initialize
    u32 size;           // 0x0c
};

}
}

extern "C" {
// Dtors of the message readers (dsd names; the D0/D1 forms are plain symbols)
void *gz_Knife_Message_KMsgFileReader_dtor_KMsgFileReader_08e1c4(void *self);
void *Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8(void *self);
void Knife_Message_TextTokenizer_finalize(void *self);
extern char Knife_Message_KMsgFileReader_vtable[]; // KMsgFileReader vtable
extern char Knife_Message_TextTokenizer_vtable[]; // TextTokenizer vtable
}

#endif
