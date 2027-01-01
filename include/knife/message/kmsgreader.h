#ifndef KNIFE_MESSAGE_KMSGREADER_H
#define KNIFE_MESSAGE_KMSGREADER_H

#include "types.h"

// Knife::Message::KMsgFileReader (kmsgfilereader.cpp): reads a KMSG text file. The three pointer words after the vtable
// are cleared by finalize.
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
    KMsgFileReader();
    virtual ~KMsgFileReader();
    void finalize(void);
    const TextHeader *findTextHeaderByTextID(u32 id) const;

    KMsgFileHeader *data; // 0x04: the file data, NULL when not open
    TextHeader *body;     // 0x08: the text headers, set by initialize
    u32 size;             // 0x0c
};

}
}

extern "C" {
void *Knife_Message_KMsgFileReader_offsetToAddress(Knife::Message::KMsgFileReader *self, u32 offset);
}

#endif
