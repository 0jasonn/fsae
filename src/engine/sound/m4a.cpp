#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/sound/m4a.h"
#include "knife/sound/knifesound_player.h"
#include "sdk/os/os_thread.h"
#include "engine/sound/m4a_vsync_api.h"
#include "engine/sound/sound_volume_state.h"

// The m4a sound driver front end (0x0208caf4 to 0x0208da4c): set-up, the per-frame update, starting and stopping songs
// by number, and the volume, pause and manual helpers.

static Knife::Sound::ArchivePlayer archivePlayer;
static Knife::Sound::Heap soundHeap;
static Knife::Sound::MemoryArchive soundArchive;
static Knife::File::FileRecord *fileRecords; // the wave files: two records a wave number, from 0x1ea on
static Knife::Sound::DataManager dataManager;
static void *soundHeapMemory;
static u8 *songBitmap;     // one bit per song number, set while the number is loaded
static u8 *sequenceBitmap; // one bit per sequence from song 0x190 on
static Knife::File::SlotInfo waveSlots[16]; // the wave data of the file records
static Knife::File::Entity *waveFiles[16];  // the files that are being loaded
static u8 soundFlags;      // bit 0: a pause is pending
static u8 waveDelay;       // frames until the pending wave id is handled
static u16 waveId;         // number of the song being started
SoundReqState soundVolumeState;

// m4aAllocWaveGroup (0x0208caf4, provisional name): for the two slots of a wave group, allocates an entity for each valid
// record whose slot is empty
void m4aAllocWaveGroup(u16 group) {
    u16 i;
    u16 index;
    Knife::File::FileRecord *record;

    for (i = 0; i < 2; i++) {
        index = (u16)(i + group * 2);
        record = &fileRecords[index];
        if (record->valid != 0) {
            if (waveSlots[index].waveData == NULL && waveFiles[index] == NULL) {
                waveFiles[index] = Knife::File::System::alloc(record->name);
            }
        }
    }
}

// m4aLoadWaveData (0x0208cb74): the group ID starts at 0x1ea; declared in functions.h
// The name m4aLoadWaveData is provisional.
void m4aLoadWaveData(u16 id) {
    m4aAllocWaveGroup(id - 0x1ea);
}

// m4aLockWaveData (0x0208cb94): sets the lock flag of the second slot of the pair and copies it to the first
void m4aLockWaveData(u16 id) {
    int first;
    Knife::File::SlotInfo *a;
    Knife::File::SlotInfo *b;

    first = (id - 0x1ea) * 2;
    a = &waveSlots[first];
    b = &waveSlots[first + 1];
    b->lockFlag = 1;
    a->lockFlag = b->lockFlag;
}

// m4aUnlockWaveData (0x0208cbe8): clears the lock flag of the pair, as m4aLockWaveData sets it
void m4aUnlockWaveData(u16 id) {
    int first;
    Knife::File::SlotInfo *a;
    Knife::File::SlotInfo *b;

    first = (id - 0x1ea) * 2;
    a = &waveSlots[first];
    b = &waveSlots[first + 1];
    b->lockFlag = 0;
    a->lockFlag = b->lockFlag;
}

// m4aRegistWaveData (0x0208cc38): stores the wave data in slot 2 * index + which and marks it registered
void m4aRegistWaveData(s32 index, s32 which, const void *waveData) {
    Knife::File::SlotInfo *slot;

    slot = &waveSlots[which + index * 2];
    slot->waveData = (void *)waveData;
    slot->registered = 1;
}

// m4aReleaseWaveData (0x0208cc60): frees the wave data of slot 2 * index + which, unless the slot is locked or still
// registered, and only when its file record is valid
extern "C" void m4aReleaseWaveData(s32 index, s32 which);
void m4aReleaseWaveData(s32 index, s32 which) {
    s32 slot;

    slot = which + index * 2;
    if (fileRecords[slot].valid == 0) {
        return;
    }
    if (waveSlots[slot].waveData == NULL) {
        return;
    }
    if (waveSlots[slot].lockFlag != 0) {
        return;
    }
    if (waveSlots[slot].registered != 0) {
        return;
    }
    GlobalFree(waveSlots[slot].waveData);
    waveSlots[slot].waveData = NULL;
}

// m4aLoadingCheck (0x0208ccc8): polls the two wave files of a sound group. TRUE when the group has nothing to load or
// both files have been read; then their data is registered as the group's wave data and the loaders are released.
#pragma opt_propagation off
BOOL m4aLoadingCheck(s32 group) {
    s32 first;
    Knife::File::Entity *none = NULL;
    Knife::File::Entity **table = waveFiles;
    s32 index;
    s32 i;
    s32 second;
    index = group - 0x1ea;
    first = index * 2;
    if (table[first] == NULL && table[second = first + 1] == NULL) {
        return TRUE;
    }
    if (table[first] != NULL && !Knife_File_Entity_isReadDone(table[first])) {
        return FALSE;
    }
    second = first + 1;
    if (table[second] != NULL && !Knife_File_Entity_isReadDone(table[second])) {
        return FALSE;
    }
    if (table[first] != NULL) {
        m4aRegistWaveData(index, 0, (const void *)Knife_File_Entity_getField54(table[first]));
    }
    if (table[second] != NULL) {
        m4aRegistWaveData(index, 1, (const void *)Knife_File_Entity_getField54(table[second]));
    }
    i = 0;
    do {
        Knife::File::System::release(table[first + i]);
        table[first + i] = none;
    } while (++i < 2);
    return TRUE;
}
#pragma opt_propagation reset

// m4aSoundInit (0x0208cda4): clears the sound globals and the wave tables, opens the two data files, sets up the
// sound heap and the archive, loads the first sound group and starts the wave table.
void m4aSoundInit(void) {
    Knife::File::Entity *entity;
    Knife::File::Entity *entity2;
    void *heapMemory;
    u32 field54;
    u32 field58;
    u16 *list;
    u32 count;
    u32 i;

    waveId = 0;
    waveDelay = 0;
    soundFlags = 0;
    MIi_CpuClearFast(0, waveSlots, 0x80);
    MIi_CpuClearFast(0, waveFiles, 0x40);

    entity = Knife::File::System::alloc("\\knife_sound.bin");
    Knife_File_Entity_sync(entity);
    {
        DatalinkReader reader;
        field54 = Knife_File_Entity_getField54(entity);
        field58 = Knife_File_Entity_getField58(entity);
        if (reader.initialize((void *)field54, field58)) {
            songBitmap = (u8 *)reader.getDataBuffer(1);
            sequenceBitmap = (u8 *)reader.getDataBuffer(2);
            fileRecords = (Knife::File::FileRecord *)reader.getDataBuffer(3);
            list = (u16 *)reader.getDataBuffer(0);
            count = (u32)reader.getDataSize(0) >> 1;
            for (i = 0; i < count; i++) {
                NNS_SndPlayerSetAllocatableChannel(i, list[i]);
            }
            reader.finalize();
        } else {
            songBitmap = NULL;
            sequenceBitmap = NULL;
            fileRecords = NULL;
        }
        Knife::File::System::release(entity);
    }

    entity2 = Knife::File::System::alloc("\\knife_sound.sdat");
    Knife_File_Entity_sync(entity2);
    Knife_Sound_System_initialize();
    heapMemory = GlobalAlloc(0x8000);
    soundHeapMemory = heapMemory;
    Knife_Sound_Heap_initialize(&soundHeap, heapMemory, 0x8000);
    field54 = Knife_File_Entity_getField54(entity2);
    Knife_Sound_MemoryArchive_initialize(&soundArchive, (void *)field54);
    knifeSoundSetWordReturnOne(&dataManager, &soundArchive, 0, 0);
    Knife_Sound_DataManager_loadGroup(&dataManager, 0, &soundHeap);
    knifeSoundSetupPlayers(&archivePlayer, &soundHeap.base);
    Knife::File::System::release(entity2);
    m4aAllocWaveGroup(0);
}

// pauseWavePlayer (0x0208cf88): pauses or resumes each playing wave handle and records the flag in the slot table
void pauseWavePlayer(s32 pause) {
    s32 i;

    for (i = 0; i < 2; i++) {
        Knife::Sound::WaveHandle *handle = Knife_Sound_System_getWaveHandle(i);
        if (handle->isValid()) {
            Knife_Sound_Handle_pause(handle, pause);
            waveSlots[i + (handle->id - 0x1ea) * 2].registered = pause;
        }
    }
}

// m4aSoundMain (0x0208d004): the per-frame sound update. Updates the sound system, polls the wave file loaders, frees
// the wave data of wave handles that stopped, then handles a pending pause or the delayed resume of a wave id.
void m4aSoundMain(void) {
    s32 i;
    s32 j;
    s32 group;
    void *handle;
    s32 delay;
    s32 pause;

    Knife_Sound_System_update();
    for (i = 0; i < 8; i++) {
        m4aLoadingCheck(i + 0x1ea);
    }
    i = group = 1;
    for (; group >= 0; group--) {
        if (Knife_Sound_System_getWaveHandle(group)->isValid() == 0) {
            for (j = i; j < 8; j++) {
                m4aReleaseWaveData(j, group);
            }
        }
    }
    if (soundFlags & 1) {
        if (NNS_SndPlayerCountPlayingSeqByPlayerNo(0xb) == 0) {
            pause = 0;
            SndVoicePool_SetPaused(pause, pause);
            pauseWavePlayer(pause);
            soundFlags &= 0xfe;
        }
    }
    delay = waveDelay;
    if (delay == 0) {
        return;
    }
    delay = delay - 1;
    waveDelay = delay;
    if ((delay & 0xff) != 0) {
        return;
    }
    if (waveId >= 0x1ea && waveId < 0x1f4) {
        pauseWavePlayer(0);
        return;
    }
    handle = Knife_Sound_System_findHandle(waveId);
    if (handle == NULL) {
        return;
    }
    Knife_Sound_Handle_pause(handle, 0);
}

// m4aSongNumStart (0x0208d118): starts the song with the given number. Numbers 0x190 to 0x1f3 go to
// m4aSongNumLoadAndStart. The other numbers index the loaded-song bitmap; a loaded song is played through the handle
// that already exists, otherwise a new sequence handle is created and tagged with the number.
void m4aSongNumStart(u16 songNum) {
    s32 index;
    s32 flag;
    void *handle;

    flag = -1;
    if (songNum >= 0x1f5) {
        index = songNum - 0x12d;
    } else if (songNum >= 0x190 && songNum <= 0x1f3) {
        m4aSongNumLoadAndStart(songNum);
        return;
    } else {
        if (songNum >= 0xc9) {
            index = songNum - 0xc9;
            flag = 0;
        } else {
            index = songNum - 1;
            if (songNum == 0xf) {
                waveDelay = 0x6c;
                if (waveId >= 0x1ea && waveId < 0x1f4) {
                    pauseWavePlayer(1);
                } else {
                    handle = Knife_Sound_System_findHandle(waveId);
                    if (handle != NULL) {
                        Knife_Sound_Handle_pause(handle, 1);
                    }
                }
            }
        }
    }
    if (songBitmap != NULL) {
        u8 mapByte = songBitmap[index / 8];
        if (mapByte & (u8)(1 << (index % 8))) {
            handle = Knife_Sound_System_findHandle(songNum);
            if (handle != NULL) {
                return;
            }
        }
    }
    handle = Knife_Sound_ArchivePlayer_startSequenceArchive(&archivePlayer, -1, -1, flag, 0, index);
    if (handle == NULL) {
        return;
    }
    if (((KnifeSoundSequenceHandle *)handle)->isValid()) {
        ((KnifeSoundSequenceHandle *)handle)->id = songNum;
    }
}

// m4aSongNumLoadAndStart (0x0208d260): starts the song with the given number. Numbers below 0x1ea are sequences. The
// others are streamed waves: the file group of the wave is loaded first, then one wave handle plays it, or two for a
// stereo song (left and right). The name m4aSongNumLoadAndStart is provisional.
void m4aSongNumLoadAndStart(u32 songNum) {
    if (songNum < 0x1ea) {
        void *handle;
        s32 index = songNum - 0x190;
        u8 loaded = 0;

        if (sequenceBitmap != NULL && waveId < 0x1ea) {
            u8 byte = sequenceBitmap[index / 8];
            u8 mask = 1 << (index % 8);
            if (byte & mask) {
                loaded = 1;
            }
        }
        Knife_Sound_DataManager_loadSequence(&dataManager, index, &soundHeap);
        handle = Knife_Sound_ArchivePlayer_startSequence(&archivePlayer, 0, index);
        if (handle == NULL) {
            return;
        }
        if (!((KnifeSoundSequenceHandle *)handle)->isValid()) {
            return;
        }
        ((KnifeSoundSequenceHandle *)handle)->id = songNum;
        if (loaded) {
            SndVoicePool_SetPaused(0, 1);
            soundFlags |= 1;
        }
        if (Knife_Sound_SequenceHandle_getPlayerNumber(handle) == 0) {
            waveId = songNum;
        }
    } else {
        u16 group = songNum - 0x1ea;

        m4aAllocWaveGroup(group);
        while (!m4aLoadingCheck(songNum)) {
            OS_YieldThread();
        }
        if (fileRecords[group * 2].stereo == 0) {
            Knife::Sound::WaveHandle *handle = Knife_Sound_System_getWaveHandle(0);
            handle->finalize();
            Knife_Sound_Handle_reset(handle);
            u16 index = group * 2;

            BOOL started = handle->play((NNSSndWaveFormat)fileRecords[index].format,
                                        waveSlots[index].waveData, 1, fileRecords[index].loopStart,
                                        fileRecords[index].loopEnd, fileRecords[index].loopCount,
                                        fileRecords[index].volume, fileRecords[index].pitch, 0x40);
            if (!started) {
                return;
            }
            handle->id = songNum;
            waveId = songNum;
            waveSlots[index].registered = 0;
        } else {
            BOOL started[2];

            for (u16 i = 0; i < 2; i++) {
                Knife::Sound::WaveHandle *handle = Knife_Sound_System_getWaveHandle(i);
                handle->finalize();
                Knife_Sound_Handle_reset(handle);
                u16 index = i + group * 2;
                Knife::File::FileRecord *record = &fileRecords[index];

                started[i] = handle->play((NNSSndWaveFormat)record->format, waveSlots[index].waveData, 1,
                                          record->loopStart, record->loopEnd, record->loopCount, record->volume,
                                          record->pitch, i * 127);
                handle->id = songNum;
                waveSlots[index].registered = 0;
            }
            if (started[0] && started[1]) {
                waveId = songNum;
            }
        }
    }
}

// m4aSongNumStop (0x0208d52c): stops the song with the given number. Numbers 0x1ea to 0x1f3 stop both wave slots;
// other numbers stop their handle, and clear the pending wave id when the handle has no player number.
void m4aSongNumStop(u16 songNum) {
    s32 i;
    void *handle;

    if (songNum >= 0x1ea && songNum < 0x1f4) {
        for (i = 0; i < 2; i++) {
            Knife_Sound_Handle_stop(Knife_Sound_System_getWaveHandle(i), 0, 0);
        }
        waveId = 0;
        return;
    }
    handle = Knife_Sound_System_findHandle(songNum);
    if (handle == NULL) {
        return;
    }
    if (Knife_Sound_SequenceHandle_getPlayerNumber(handle) == 0) {
        waveId = 0;
    }
    Knife_Sound_Handle_stop(handle, 0, 0);
}

// m4aMPlayAllStop (0x0208d5b4): stops every sound and clears the pending wave id
void m4aMPlayAllStop(void) {
    Knife_Sound_System_fwd_08c630();
    waveId = 0;
}

// SoundNop_0208d5d0 (0x0208d5d0): does nothing
void SoundNop_0208d5d0(void) {
}

// m4aSoundVSync (0x0208d5d4): does nothing; declared in functions.h
// The name m4aSoundVSync is provisional.
void m4aSoundVSync(void) {
}

// SoundVSyncOff_rev01 (0x0208d5d8): pauses the sound system and the wave player
void SoundVSyncOff_rev01(void) {
    Knife_Sound_System_pause(1);
    pauseWavePlayer(1);
}

// SoundVSyncOn_rev01 (0x0208d5f4): resumes the sound system and the wave player
void SoundVSyncOn_rev01(void) {
    Knife_Sound_System_pause(0);
    pauseWavePlayer(0);
}

// m4aSongNumStartOrContinue (0x0208d610): continues the song when it is already playing, otherwise starts it
void m4aSongNumStartOrContinue(u16 songNum) {
    if (m4aSongNumIsPlaying(songNum) != 0) {
        m4aSongNumContinue(songNum, 0);
        return;
    }
    m4aSongNumStart(songNum);
}

// m4aSongNumSetVolume (0x0208d63c): sets the level of the song with the given number (both wave slots for numbers
// 0x1ea to 0x1f3, otherwise its handle). The level is scaled by 16 and kept to 16 bits.
void m4aSongNumSetVolume(u16 songNum, u16 volume) {
    u16 level;
    s32 i;
    void *handle;

    level = (u16)(volume << 4);
    if (songNum >= 0x1ea && songNum < 0x1f4) {
        for (i = 0; i < 2; i++) {
            Knife_Sound_Handle_stop(Knife_Sound_System_getWaveHandle(i), level, 1);
        }
        return;
    }
    handle = Knife_Sound_System_findHandle(songNum);
    if (handle == NULL) {
        return;
    }
    Knife_Sound_Handle_stop(handle, level, 1);
}

// m4aSongNumContinue (0x0208d6a8): resumes the song with the given number at the given level (the low 12 bits of arg,
// scaled by 16): both wave slots for numbers 0x1ea to 0x1f3, otherwise the sequence handle. Starts the song when it is
// not playing.
void m4aSongNumContinue(u16 songNum, u32 arg) {
    s32 i;
    void *handle;
    u16 slot;
    s32 level;
    Knife::Sound::WaveHandle *wave;
    s32 notPlaying;
    s32 waveIndex;

    level = (arg & 0xfff) << 4;
    if (songNum >= 0x1ea && songNum < 0x1f4) {
        waveIndex = songNum - 0x1ea;
        notPlaying = 1;
        for (i = 0; i < 2; i++) {
            slot = i + waveIndex * 2;
            wave = Knife_Sound_System_getWaveHandle(i);
            if (songNum == wave->id) {
                Knife_Sound_Handle_volume(wave, fileRecords[slot].volume, level);
                Knife_Sound_Handle_pause(wave, 0);
                notPlaying = 0;
            }
        }
        if (notPlaying) {
            m4aSongNumStart(songNum);
        }
    } else {
        handle = Knife_Sound_System_findHandle(songNum);
        if (handle != NULL) {
            Knife_Sound_Handle_volume(handle, 0x7f, level);
            Knife_Sound_Handle_pause(handle, 0);
        } else {
            m4aSongNumStart(songNum);
        }
    }
}

// m4aSongNumSetPlayerValue (0x0208d790): forwards a value to the sequence player of a song that is not a wave slot
// (numbers 0x1ea to 0x1f3 do nothing)
void m4aSongNumSetPlayerValue(u16 songNum, s32 value) {
    void *handle;

    if (songNum >= 0x1ea && songNum < 0x1f4) {
        return;
    }
    handle = Knife_Sound_System_findHandle(songNum);
    if (handle == NULL) {
        return;
    }
    Knife_Sound_SequenceHandle_fwdPlayer_08c4a0(handle, value);
}

// m4aSongNumSetParam (0x0208d7c8): sets the parameter of both wave slots (numbers 0x1ea to 0x1f3) or of the song
// handle. The second argument is not read.
void m4aSongNumSetParam(u16 songNum, u16 unused, s32 param) {
    s32 i;
    void *handle;

    if (songNum >= 0x1ea && songNum < 0x1f4) {
        for (i = 0; i < 2; i++) {
            Knife_Sound_Handle_volume(Knife_Sound_System_getWaveHandle(i), param, 0);
        }
        return;
    }
    handle = Knife_Sound_System_findHandle(songNum);
    if (handle == NULL) {
        return;
    }
    Knife_Sound_Handle_volume(handle, param, 0);
}

// MPlayGetVolume (0x0208d830): the volume of a song. For the wave numbers (0x1ea to 0x1f3) it is the average of the two
// wave slots, otherwise the volume of the sequence handle (0 when the song is not playing).
u16 MPlayGetVolume(u16 songNum) {
    u16 volume = 0;
    s32 slot;
    void *handle;

    if (songNum >= 0x1ea && songNum < 0x1f4) {
        for (slot = 0; slot < 2; slot++) {
            volume = (u16)(volume + (u16)knifeSoundGetFlag0e(Knife_Sound_System_getWaveHandle(slot)));
        }
        volume = volume / 2;
    } else {
        handle = Knife_Sound_System_findHandle(songNum);
        if (handle != NULL) {
            volume = (u16)knifeSoundGetFlag0e(handle);
        }
    }
    return volume;
}

// m4aSongNumIsPlaying (0x0208d8a4): whether the song with the given number is playing. Wave numbers 0x1ea to 0x1f3
// check the first wave slot.
u32 m4aSongNumIsPlaying(u16 songNum) {
    Knife::Sound::WaveHandle *wave;
    void *handle;

    if (songNum >= 0x1ea && songNum < 0x1f4) {
        wave = Knife_Sound_System_getWaveHandle(0);
        if (wave->isValid() != 0) {
            if (songNum == wave->id) {
                return 1;
            }
        }
        return 0;
    }
    handle = Knife_Sound_System_findHandle(songNum);
    if (handle != NULL) {
        if (((KnifeSoundSequenceHandle *)handle)->isValid() != 0) {
            return 1;
        }
    }
    return 0;
}

// m4aMusicGetVolume (0x0208d92c): the volume of the current wave song (tail call of MPlayGetVolume)
u16 m4aMusicGetVolume(void) {
    return MPlayGetVolume(waveId);
}

// m4aMusicSetVolume (0x0208d944): sets the parameter of the current wave song (tail call of m4aSongNumSetParam)
extern "C" void m4aMusicSetVolume(u16 a, u16 b);
void m4aMusicSetVolume(u16 a, u16 b) {
    m4aSongNumSetParam(waveId, a, b);
}

// m4aEnterManual (0x0208d968): stops the music, updates the sound system and sets the master volume and both wave
// volumes to the maximum
void m4aEnterManual(void) {
    m4aMPlayAllStop();
    Knife_Sound_System_update();
    NNS_SndSetMasterVolume(0x7f);
    NNS_SndPlayerSetPlayerVolume(0, 0x7f);
    NNS_SndPlayerSetPlayerVolume(1, 0x7f);
    SndMaster_SetPan(0);
}

// m4aEnterManualAlias (0x0208d9a8): alias of m4aEnterManual, tail call
extern "C" void m4aEnterManualAlias(void);
void m4aEnterManualAlias(void) {
    m4aEnterManual();
}

// m4aSoundResume (0x0208d9b4): resumes the sound system (pause off)
void m4aSoundResume(void) {
    Knife_Sound_System_pause(0);
}

// loadFile (0x0208d9c4): reads a whole file into memory from the EL global area, aligned as given. The size goes to
// *size; returns the block, or NULL when the file cannot be opened or read in full.
void *loadFile(u32 *size, const char *path, s32 align) {
    u8 file[0x48];
    u32 length;
    void *buffer;

    if (GzFile_open(file, path) == 1) {
        length = GzFile_getLength(file);
        *size = length;
        buffer = EL_GetGlobalAdr(length, align);
        if (*size != GzFile_read(file, buffer, *size)) {
            GlobalFree(buffer);
            buffer = NULL;
        }
        GzFile_close(file);
    } else {
        return NULL;
    }
    return buffer;
}
