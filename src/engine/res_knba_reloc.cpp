#include "engine/functions.h"
#include "types.h"

// The animation bank of a KNBA chunk (the NitroSystem G2d animation bank layout). The pointers hold offsets in the file.
typedef struct KnbaFrame {
    void *content; // 0x00: from the frame contents
    u16 duration;  // 0x04
    u16 pad;       // 0x06
} KnbaFrame;

typedef struct KnbaSequence {
    u16 frameCount;    // 0x00
    u16 loopStart;     // 0x02
    u32 animType;      // 0x04
    u32 playMode;      // 0x08
    KnbaFrame *frames; // 0x0c: from the bank's frame array
} KnbaSequence;

typedef struct KnbaExtensionRecord {
    u16 valueCount;       // 0x00
    u16 unk_02;           // 0x02
    u32 valueTableOffset; // 0x04: from the extension data
    u32 valuesOffset;     // 0x08: from the extension data
} KnbaExtensionRecord;

typedef struct KnbaBankHeader {
    u16 sequenceCount;        // 0x00
    u16 frameTotal;           // 0x02
    KnbaSequence *sequences;  // 0x04: from the bank
    KnbaFrame *frames;        // 0x08: from the bank
    void *contents;           // 0x0c: from the bank
    void *stringBank;         // 0x10
    void *extension;          // 0x14: from the bank, 0 when there is no extended data
} KnbaBankHeader;

#define UNPACK(T, ptr, base) ((T)((u32)(base) + (u32)(ptr)))

// ResChunk_RelocateKNBA (0x020c2cc0, provisional name): turns the offsets of the animation bank (sequences, their
// frames and the extended attribute data) into pointers.
void ResChunk_RelocateKNBA(u8 *body) {
    KnbaSequence *sequence;
    u8 *extension;
    u32 extensionOffset;
    u32 i;
    u32 *data;
    u32 j;
    KnbaExtensionRecord *record;
    KnbaFrame *frameHead;
    KnbaFrame *frame;
    void *contents;
    u16 sequenceIndex;
    KnbaBankHeader *header;
    u16 frameIndex;
    KnbaSequence *sequences;

    header = (KnbaBankHeader *)body;
    sequences = (KnbaSequence *)((u32)header->sequences + (u32)header);
    frameHead = (KnbaFrame *)((u32)header->frames + (u32)header);
    header->sequences = sequences;
    header->frames = frameHead;
    contents = (void *)((u32)header->contents + (u32)header);
    header->contents = contents;
    for (sequenceIndex = 0; sequenceIndex < header->sequenceCount; sequenceIndex++) {
        sequences[sequenceIndex].frames = UNPACK(KnbaFrame *, sequences[sequenceIndex].frames, frameHead);
        for (frameIndex = 0; frameIndex < sequences[sequenceIndex].frameCount; frameIndex++) {
            frame = sequences[sequenceIndex].frames + frameIndex;
            frame->content = UNPACK(void *, frame->content, contents);
        }
    }

    extensionOffset = (u32)header->extension;
    if (extensionOffset != 0) {
        extension = (u8 *)(extensionOffset + (u32)body);
        header->extension = extension;
        data = (u32 *)(extension + 8);
        data[1] += (u32)data;
        for (i = 0; i < *(u16 *)data; i++) {
            record = &((KnbaExtensionRecord *)data[1])[i];
            record->valueTableOffset += (u32)data;
            record->valuesOffset += (u32)data;
            for (j = 0; j < record->valueCount; j++) {
                ((u32 *)record->valuesOffset)[j] += (u32)data;
            }
        }
    }
}
