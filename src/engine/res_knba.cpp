#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/nns_g2d.h"
#include "engine/res_anim.h"
#include "types.h"

// The animation bank files of the NITRO 2D library (NANR): getting the bank of a file and turning the offsets in it
// into pointers.

// NNS_G2dGetUnpackedAnimBank: the animation bank of an NANR file
s32 NNS_G2dGetUnpackedAnimBank(void *file, KnbaBankHeader **out) {
    return ((s32 (*)(void *, KnbaBankHeader **))ResChunk_OpenKNBA)(file, out);
}

// The animation bank of a KNBA chunk (the NitroSystem G2d animation bank layout). The pointers hold offsets in the file.
typedef struct KnbaExtensionRecord {
    u16 valueCount;       // 0x00
    u16 unk_02;           // 0x02
    u32 valueTableOffset; // 0x04: from the extension data
    u32 valuesOffset;     // 0x08: from the extension data
} KnbaExtensionRecord;

#define UNPACK(T, ptr, base) ((T)((u32)(base) + (u32)(ptr)))

// NNS_G2dUnpackNAN (0x020c2cc0, NitroSystem library): turns the offsets of the animation bank (sequences, their
// frames and the extended attribute data) into pointers.
void NNS_G2dUnpackNAN(u8 *body) {
    ResAnimSequence *sequence;
    u8 *extension;
    u32 extensionOffset;
    u32 i;
    u32 *data;
    u32 j;
    KnbaExtensionRecord *record;
    ResAnimFrame *frameHead;
    ResAnimFrame *frame;
    void *contents;
    u16 sequenceIndex;
    KnbaBankHeader *header;
    u16 frameIndex;
    ResAnimSequence *sequences;

    header = (KnbaBankHeader *)body;
    sequences = (ResAnimSequence *)((u32)header->sequences + (u32)header);
    frameHead = (ResAnimFrame *)((u32)header->frames + (u32)header);
    header->sequences = sequences;
    header->frames = frameHead;
    contents = (void *)((u32)header->contents + (u32)header);
    header->contents = contents;
    for (sequenceIndex = 0; sequenceIndex < header->sequenceCount; sequenceIndex++) {
        sequences[sequenceIndex].frames = UNPACK(ResAnimFrame *, sequences[sequenceIndex].frames, frameHead);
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
