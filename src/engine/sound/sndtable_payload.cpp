#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndrecord.h"

extern "C" {
u32 NNS_SndArcGetFileSize(u32 index);
s32 NNS_SndArcReadFile(s32 index, void *payload, u32 size, s32 flag);
void DC_StoreRange(void *start, u32 size);
}

// SndArc_LoadFile: makes a payload of the table size at index (word at +0x10 of the table entry) in the record. The record
// is the last argument. Returns the payload, or 0 when the size or the record is missing or the payload cannot be set up.
extern "C" void *SndArc_LoadFile(s32 index, void *callback, void *data, s32 index2, void *record);
void *SndArc_LoadFile(s32 index, void *callback, void *data, s32 index2, void *record) {
    u32 size;
    void *payload;

    size = NNS_SndArcGetFileSize(index);
    if (size == 0) {
        return 0;
    }
    if (record == 0) {
        return 0;
    }
    payload = NNS_SndHeapAlloc(record, size + 0x20, callback, data, index2);
    if (payload == 0) {
        return 0;
    }
    if (NNS_SndArcReadFile(index, payload, size, 0) != (s32)size) {
        return 0;
    }
    DC_StoreRange(payload, size);
    return payload;
}
