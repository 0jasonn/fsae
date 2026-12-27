#include "engine/functions.h"
#include "engine/sound/sndstate_entries_api.h"
#include "knife/sound/knifesound_player.h"
#include "global.h"
#include "engine/sound/sndsys_api.h"
#include "engine/menusound.h"
#include "engine/sound/sndarchive_api.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/sound/sndbank_acquire_api.h"
#include "ui/sndwavearc.h"
#include "engine/sound/sndstate_wave_ref.h"
#include "engine/sound/sndbank_wave_api.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndrecord.h"
#include "engine/sound/sndbank_api.h"
#include "sdk/snd/snd_bank.h"
#include "sdk/snd/obj_get38_api.h"
#include "sdk/os/dc_cache.h"
#include "engine/sound/sndtable_api.h"
#include "engine/entity.h"

// The sound archive loader (NNS_SndArcLoad*): reads the sequences, sequence archives, banks and wave archives of the
// current archive into a sound heap, assigns the wave archives to the banks and releases them through heap callbacks.

// NNS_SndArcLoadGroup (0x020c0c28): loads the items of a group; TRUE on success.
BOOL NNS_SndArcLoadGroup(u32 id, u32 value) {
    return NNSi_SndArcLoadGroup(id, value) == 0;
}

// NNS_SndArcLoadSeq (0x020c0c40): loads a sequence with its bank and wave archives; TRUE on success.
s32 NNS_SndArcLoadSeq(void *obj, s32 value) {
    return NNSi_SndArcLoadSeq((s32)obj, 0xff, (void *)value, 1, 0) == 0;
}

extern "C" u8 *NNS_SndArcGetGroupInfo(u32 id);

// NNSi_SndArcLoadGroup (0x020c0c70): loads the items of a group: each entry by its kind (0 sequence, 1 bank, 2 wave
// archive, 3 sequence archive). The first nonzero result is returned; 1 when there is no such group, 0 when all are
// loaded.
s32 NNSi_SndArcLoadGroup(u32 id, u32 a1) {
    SndArchiveGroupInfo *table;
    SndArchiveGroupItem *entry;
    u32 i;
    s32 result;

    table = (SndArchiveGroupInfo *)NNS_SndArcGetGroupInfo(id);
    if (table == NULL) {
        return 1;
    }
    i = 0;
    if (i < table->count) {
        do {
            entry = &table->items[i];
            switch (entry->kind) {
            case 0:
                result = NNSi_SndArcLoadSeq(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 3:
                result = NNSi_SndArcLoadSeqArc(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 1:
                result = NNSi_SndArcLoadBank(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            case 2:
                result = NNSi_SndArcLoadWaveArc(entry->index, entry->loadFlags, (void *)a1, 1, 0);
                if (result != 0) {
                    return result;
                }
                break;
            }
            i++;
        } while (i < table->count);
    }
    return 0;
}

extern "C" {
u32 NNS_SndArcGetFileAddress(s32 index);
}

// NNSi_SndArcLoadSeq (0x020c0d6c): loads the parts of a sequence that loadFlag selects (bit 0 the sequence, bit 1 the
// bank, bit 2 the wave archives). Returns 0, or 2 when there is no such sequence, 6 when it cannot be loaded, or the
// result of NNSi_SndArcLoadBank. The address of the sequence goes to out when it is not null.
s32 NNSi_SndArcLoadSeq(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out) {
    MenuSoundEntry *entry;
    s32 status;
    void *result;

    entry = (MenuSoundEntry *)NNS_SndArcGetSeqInfo(index);
    if (entry == 0) {
        return 2;
    }
    status = NNSi_SndArcLoadBank(entry->bankIndex, flags, record, flag, 0);
    if (status != 0) {
        return status;
    }
    if ((flags & 1) != 0) {
        result = SndBank_AcquireSeqData(entry->fileIndex, record, flag);
        if (result == 0) {
            return 6;
        }
    } else {
        result = (void *)NNS_SndArcGetFileAddress(entry->fileIndex);
    }
    if (out != 0) {
        *out = (MenuSoundData *)result;
    }
    return 0;
}

// NNSi_SndArcLoadSeqArc (0x020c0df0): the same for a sequence archive (bit 3); 7 when it cannot be loaded.
s32 NNSi_SndArcLoadSeqArc(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out) {
    MenuSoundEntry *entry;
    void *result;

    entry = (MenuSoundEntry *)NNS_SndArcGetSeqArcInfo(index);
    if (entry == 0) {
        return 3;
    }
    if ((flags & 8) != 0) {
        result = SndBank_AcquireSeqArcData(entry->fileIndex, record, flag);
        if (result == 0) {
            return 7;
        }
    } else {
        result = (void *)NNS_SndArcGetFileAddress(entry->fileIndex);
    }
    if (out != 0) {
        *out = (MenuSoundData *)result;
    }
    return 0;
}

typedef struct SndStateBankEntry {
    u32 bankIndex;
    u16 waveIndices[4];
} SndStateBankEntry;

// Resolve a bank descriptor and process its four wave slots. Errors from nested lookups are returned unchanged.
s32 NNSi_SndArcLoadBank(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out) {
    SndStateBankEntry *stateEntry;
    MenuSoundData *bank;
    void *wave;
    u32 result;
    s32 slot;
    SndStateAcquireDescriptor *descriptor;

    stateEntry = (SndStateBankEntry *)NNS_SndArcGetBankInfo(index);
    if (stateEntry == 0) {
        return 4;
    }
    if ((flags & 2) != 0) {
        bank = (MenuSoundData *)SndBank_AcquireBank(stateEntry->bankIndex, record, flag);
        if (bank == 0) {
            return 8;
        }
    } else {
        bank = (MenuSoundData *)NNS_SndArcGetFileAddress((s32)stateEntry->bankIndex);
    }
    slot = 0;
    do {
        if (stateEntry->waveIndices[slot] != 0xffff) {
            descriptor = (SndStateAcquireDescriptor *)NNS_SndArcGetWaveArcInfo(stateEntry->waveIndices[slot]);
            if (descriptor == 0) {
                return 5;
            }
            result = NNSi_SndArcLoadWaveArc(stateEntry->waveIndices[slot], flags, record, flag, &wave);
            if (result != 0) {
                return result;
            }
            if ((descriptor->kind & 1) != 0 && (flags & 4) != 0) {
                if (!SndBank_LoadUsedWaveData(wave, bank, slot, descriptor->index, record)) {
                    return 9;
                }
            }
            if (bank != 0 && wave != 0) {
                SND_AssignWaveArc((SndBank *)bank, slot, (SndWaveArc *)wave);
            }
        }
        slot++;
    } while (slot < 4);
    if (out != 0) {
        *out = bank;
    }
    return 0;
}

extern "C" {
void *SndBank_AcquireWaveArc(s32 index, void *record, s32 flag);
}

// Resolve the state entry, acquire a wave or wave archive when requested, and optionally return the resolved table word.
s32 NNSi_SndArcLoadWaveArc(s32 index, u32 flags, void *record, s32 flag, void **out) {
    SndStateAcquireDescriptor *descriptor;
    void *result;

    descriptor = (SndStateAcquireDescriptor *)NNS_SndArcGetWaveArcInfo(index);
    if (descriptor == 0) {
        return 5;
    }
    if ((flags & 4) != 0) {
        if ((descriptor->kind & 1) != 0) {
            result = SndBank_AcquireWaveArc((s32)descriptor->index, record, flag);
        } else {
            result = SndBank_AcquireWave((s32)descriptor->index, record, flag);
        }
        if (result == 0) {
            return 9;
        }
    } else {
        result = (void *)NNS_SndArcGetFileAddress((s32)descriptor->index);
    }
    if (out != 0) {
        *out = result;
    }
    return 0;
}

extern "C" {
u32 NNS_SndArcGetFileSize(u32 index);
void DC_StoreRange(void *start, u32 size);
}

// SndArc_LoadFile (0x020c1014, provisional name): loads file index of the archive into a new block of the sound heap in
// the last argument. Returns the block, or 0 when the file is empty, there is no heap, or the block cannot be allocated
// or read.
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

extern "C" {
void NNS_SndArcSetFileAddress(s32 index, u32 value);
void *SndArc_LoadFile(s32 index, void *callback, void *data, s32 index2, void *record);
void SndBank_ReleaseSeqData(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseBank(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseWave(void *obj, u32 size, void *data, s32 index);
}

// The four SndBank_Acquire* functions share one body. They return the table word at index when it is set. Otherwise
// they build the entry with SndArc_LoadFile (the release callback is the argument), and when flag is set they keep the
// result in the table and use the current sound state as data. SndBank_AcquireSeqData and SndBank_AcquireSeqArcData are
// the same code.

// SndBank_AcquireSeqData.
extern "C" void *SndBank_AcquireSeqData(s32 index, void *record, s32 flag);
void *SndBank_AcquireSeqData(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseSeqData, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}

// SndBank_AcquireSeqArcData.
extern "C" void *SndBank_AcquireSeqArcData(s32 index, void *record, s32 flag);
void *SndBank_AcquireSeqArcData(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseSeqData, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}

// Returns bank file index, loading it with SndBank_ReleaseBank as dispose callback when it is not loaded yet.
void *SndBank_AcquireBank(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseBank, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}

// Returns wave file index, loading it with SndBank_ReleaseWave as dispose callback when it is not loaded yet.
void *SndBank_AcquireWave(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseWave, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}

// SndBank_AcquireWaveArc (0x020c1268): returns the wave archive of the table entry when it is cached. Otherwise it
// reads the archive header to learn the entry count, makes a record in the heap, reads the archive into it, copies
// (the header buffer is addressed once through sndArcState.hdr and once as data_021848b4: two literals in the ROM)
// the entry block behind the entries, clears it, flushes the cache and (when flag is set) caches the result.
void *SndBank_AcquireWaveArc(s32 index, void *record, s32 flag) {
    void *data;
    s32 doubleSize;
    SndWaveArc *arc;
    s32 entrySize;
    s32 bytesRead;

    arc = (SndWaveArc *)NNS_SndArcGetFileAddress(index);
    if (arc == 0) {
        data = 0;
        if (NNS_SndArcReadFile(index, sndArcState.hdr, 0x3c, 0) != 0x3c) {
            return 0;
        }
        entrySize = data_021848b4[0x38 / 4] << 2;
        doubleSize = entrySize << 1;
        if (record == 0) {
            return 0;
        }
        if (flag != 0) {
            data = NNS_SndArcGetCurrent();
        }
        arc = (SndWaveArc *)NNS_SndHeapAlloc(record, doubleSize + 0x5c, (void *)SndBank_ReleaseWaveArc, data, index);
        if (arc == 0) {
            return 0;
        }
        data = 0;
        bytesRead = NNS_SndArcReadFile(index, arc, entrySize + 0x3c, 0);
        if (bytesRead != entrySize + 0x3c) {
            return 0;
        }
        MI_CpuCopy8(arc->waveAddress, &arc->waveAddress[arc->waveCount], entrySize);
        MI_CpuFill8(arc->waveAddress, 0, entrySize);
        DC_StoreRange(arc, doubleSize + 0x3c);
        if (flag != 0) {
            NNS_SndArcSetFileAddress(index, (u32)arc);
        }
    }
    return arc;
}

extern "C" {
void SND_InvalidateSeqData(void *obj, void *end);
void SND_InvalidateBankData(void *obj, void *end);
void SND_InvalidateWaveData(void *obj, void *end);
}

extern "C" u32 NNS_SndArcGetFileAddress(s32 index);
extern "C" void NNS_SndArcSetFileAddress(s32 index, u32 value);

// SndBank_Detach: when data is not null, disables interrupts, exchanges the current archive pointer with data, and clears the table
// entry at index when it belongs to obj. Then the pointer is restored and the interrupts too.
void SndBank_Detach(void *obj, void *data, s32 index) {
    SndArchive *saved;
    u32 irq;

    if (data == 0) {
        return;
    }
    irq = OS_DisableInterrupts();
    saved = NNS_SndArcSetCurrent((SndArchive *)data);
    if ((u32)obj == NNS_SndArcGetFileAddress(index)) {
        NNS_SndArcSetFileAddress(index, 0);
    }
    NNS_SndArcSetCurrent(saved);
    OS_RestoreInterrupts(irq);
}

// SndBank_ReleaseSeqData: detaches obj, then invalidates its sequence data for size bytes.
extern "C" void SndBank_ReleaseSeqData(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseSeqData(void *obj, u32 size, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_InvalidateSeqData(obj, (u8 *)obj + size);
}

// SndBank_ReleaseBank: detaches obj, invalidates its bank data for size bytes and destroys the bank.
extern "C" void SndBank_ReleaseBank(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseBank(void *obj, u32 size, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_InvalidateBankData(obj, (u8 *)obj + size);
    SND_DestroyBank((SndBank *)obj);
}

// SndBank_ReleaseWave: detaches obj, invalidates its wave data for size bytes and destroys the wave archive.
extern "C" void SndBank_ReleaseWave(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseWave(void *obj, u32 size, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_InvalidateWaveData(obj, (u8 *)obj + size);
    SND_DestroyWaveArc((SndWaveArc *)obj);
}

// SndBank_ReleaseWaveArc: detaches obj and destroys its wave archive (the second argument is not used).
void SndBank_ReleaseWaveArc(void *obj, s32 unused, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_DestroyWaveArc((SndWaveArc *)obj);
}

// SndBank_ReleaseWaveData: when the wave address stored for index is obj, clears it, then invalidates obj's wave data
// for size bytes.
void SndBank_ReleaseWaveData(void *obj, u32 size, void *table, s32 index) {
    if (obj == SND_GetWaveDataAddress((SndWaveArc *)table, index)) {
        SND_SetWaveDataAddress((SndWaveArc *)table, index, 0);
    }
    SND_InvalidateWaveData(obj, (u8 *)obj + size);
}

// SndBank_LoadWaveData (0x020c14d8, provisional name): loads wave waveNo of the wave archive when it is not loaded yet: the data runs from the wave's file offset (kept in
// the second half of the offset table) to the next one, or to the end of the file for the last wave. Returns TRUE when
// the wave is loaded.
BOOL SndBank_LoadWaveData(void *table, s32 waveNo, s32 fileIndex, void *record) {
    void *buffer;
    s32 size;
    u32 end;
    s32 index;
    u32 start;
    u32 count;
    SndWaveArc *waveArc = (SndWaveArc *)table;

    if (SND_GetWaveDataAddress(waveArc, waveNo) != 0) {
        return 1;
    }
    count = SND_GetWaveDataCount(waveArc);
    index = waveArc->waveCount + waveNo;
    start = waveArc->waveAddress[index];
    if (waveNo < count - 1) {
        end = waveArc->waveAddress[index + 1];
    } else {
        end = waveArc->fileSize;
    }
    size = end - start;
    if (record == 0) {
        return 0;
    }
    buffer = NNS_SndHeapAlloc(record, size + 0x20, (void *)SndBank_ReleaseWaveData, waveArc, waveNo);
    if (buffer == 0) {
        return 0;
    }
    if (size != NNS_SndArcReadFile(fileIndex, buffer, size, start)) {
        return 0;
    }
    DC_StoreRange(buffer, size);
    SND_SetWaveDataAddress(waveArc, waveNo, (u32)buffer);
    return 1;
}

// Scan the bank's instrument data and assign the matching wave archive data.
BOOL SndBank_LoadUsedWaveData(void *table, void *bank, u32 archiveIndex, s32 fileIndex, void *record) {
    SndInstDataPosition firstPosition;
    SndInstDataPosition position;
    SndInstDataEntry entry;
    SndInstDataEntry *entryPtr;
    SndInstDataPosition *positionPtr;

    firstPosition = SND_GetFirstInstDataPos();
    position = firstPosition;
    positionPtr = &position;
    if (bank == 0) {
        return 0;
    }
    entryPtr = &entry;
    if (SND_GetNextInstData(bank, entryPtr, positionPtr) != 0) {
        do {
            if (entry.type == 1 && archiveIndex == entry.param.archiveIndex) {
                if (!SndBank_LoadWaveData(table, entry.param.waveIndex, fileIndex, record)) {
                    return 0;
                }
            }
        } while (SND_GetNextInstData(bank, entryPtr, positionPtr) != 0);
    }
    return 1;
}
