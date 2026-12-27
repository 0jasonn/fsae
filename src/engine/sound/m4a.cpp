#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/sound/m4a.h"
#include "knife/sound/knife_sound_4.h"
#include "knife/sound/knifesound_player.h"
#include "sdk/os/os_thread.h"
#include "engine/sound/m4a_vsync_api.h"

Knife::File::FileTable m4aSoundWork;

// The m4a sound driver front end (0x0208cda4 to 0x0208da4c): set-up, the per-frame update, starting and stopping songs by
// number, and the volume, pause and manual helpers. The unit owns the sound globals at 0x02176238.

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

    m4aSoundWork.waveId = 0;
    m4aSoundWork.delay = 0;
    m4aSoundWork.flags = 0;
    MIi_CpuClearFast(0, knifeFileSlotInfos, 0x80);
    MIi_CpuClearFast(0, knifeFileSlotEntities, 0x40);

    entity = Knife::File::System::alloc(m4aSoundTableFilePath);
    Knife_File_Entity_sync(entity);
    {
        DatalinkReader reader;
        field54 = Knife_File_Entity_getField54(entity);
        field58 = Knife_File_Entity_getField58(entity);
        if (reader.initialize((void *)field54, field58)) {
            m4aSoundWork.bitmap = (u8 *)reader.getDataBuffer(1);
            m4aSoundWork.sequenceBitmap = (u8 *)reader.getDataBuffer(2);
            m4aSoundWork.records = (Knife::File::FileRecord *)reader.getDataBuffer(3);
            list = (u16 *)reader.getDataBuffer(0);
            count = (u32)reader.getDataSize(0) >> 1;
            for (i = 0; i < count; i++) {
                NNS_SndPlayerSetAllocatableChannel(i, list[i]);
            }
            reader.finalize();
        } else {
            m4aSoundWork.bitmap = NULL;
            m4aSoundWork.sequenceBitmap = NULL;
            m4aSoundWork.records = NULL;
        }
        Knife::File::System::release(entity);
    }

    entity2 = Knife::File::System::alloc(m4aSoundArchiveFilePath);
    Knife_File_Entity_sync(entity2);
    Knife_Sound_System_initialize();
    heapMemory = GlobalAlloc(0x8000);
    m4aSoundWork.heapMemory = heapMemory;
    Knife_Sound_Heap_initialize(m4aSoundWork.heap, heapMemory, 0x8000);
    field54 = Knife_File_Entity_getField54(entity2);
    Knife_Sound_MemoryArchive_initialize(knifeSoundMemoryArchive, (void *)field54);
    knifeSoundSetWordReturnOne(m4aSoundWork.dataManager, knifeSoundMemoryArchive, 0, 0);
    Knife_Sound_DataManager_loadGroup(m4aSoundWork.dataManager, 0, m4aSoundWork.heap);
    knifeSoundSetupPlayers(m4aSoundWork.archivePlayer, (void **)m4aSoundWork.heap);
    Knife::File::System::release(entity2);
    Knife::File::System::allocGroup(0);
}

// pauseWavePlayer (0x0208cf88): pauses or resumes each playing wave handle and records the flag in the slot table
void pauseWavePlayer(s32 pause) {
    s32 i;

    for (i = 0; i < 2; i++) {
        Knife::Sound::WaveHandle *handle = (Knife::Sound::WaveHandle *)Knife_Sound_System_getWaveHandle(i);
        if (handle->isValid()) {
            Knife_Sound_Handle_pause(handle, pause);
            knifeFileSlotInfos[i + (*(s32 *)((u8 *)handle + 0x4) - 0x1ea) * 2].registered = pause;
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
        if (((Knife::Sound::WaveHandle *)Knife_Sound_System_getWaveHandle(group))->isValid() == 0) {
            for (j = i; j < 8; j++) {
                m4aReleaseWaveData(j, group);
            }
        }
    }
    if (m4aSoundWork.flags & 1) {
        if (NNS_SndPlayerCountPlayingSeqByPlayerNo(0xb) == 0) {
            pause = 0;
            SndVoicePool_SetPaused(pause, pause);
            pauseWavePlayer(pause);
            m4aSoundWork.flags &= 0xfe;
        }
    }
    delay = m4aSoundWork.delay;
    if (delay == 0) {
        return;
    }
    delay = delay - 1;
    m4aSoundWork.delay = delay;
    if ((delay & 0xff) != 0) {
        return;
    }
    if (m4aSoundWork.waveId >= 0x1ea && m4aSoundWork.waveId < 0x1f4) {
        pauseWavePlayer(0);
        return;
    }
    handle = Knife_Sound_System_findHandle(m4aSoundWork.waveId);
    if (handle == NULL) {
        return;
    }
    Knife_Sound_Handle_pause(handle, 0);
}

// m4aSongNumStart (0x0208d118): starts the song with the given number. Numbers 0x190 to 0x1f3 go to m4aSongNumLoadAndStart. The
// other numbers index the loaded-song bitmap; a loaded song is played through the handle that already exists, otherwise
// a new sequence handle is created and tagged with the number.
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
                m4aSoundWork.delay = 0x6c;
                if (m4aSoundWork.waveId >= 0x1ea && m4aSoundWork.waveId < 0x1f4) {
                    pauseWavePlayer(1);
                } else {
                    handle = Knife_Sound_System_findHandle(m4aSoundWork.waveId);
                    if (handle != NULL) {
                        Knife_Sound_Handle_pause(handle, 1);
                    }
                }
            }
        }
    }
    if (m4aSoundWork.bitmap != NULL) {
        u8 mapByte = m4aSoundWork.bitmap[index / 8];
        if (mapByte & (u8)(1 << (index % 8))) {
            handle = Knife_Sound_System_findHandle(songNum);
            if (handle != NULL) {
                return;
            }
        }
    }
    handle = Knife_Sound_ArchivePlayer_startSequenceArchive(m4aSoundWork.archivePlayer, -1, -1, flag, 0, index);
    if (handle == NULL) {
        return;
    }
    if (((KnifeSoundSequenceHandle *)handle)->isValid()) {
        ((KnifeSoundSequenceHandle *)handle)->id = songNum;
    }
}

// m4aSongNumLoadAndStart (0x0208d260): starts the song with the given number. Numbers below 0x1ea are sequences. The others are
// streamed waves: the file group of the wave is loaded first, then one wave handle plays it, or two for a stereo song
// (left and right).
// The name m4aSongNumLoadAndStart is provisional.
void m4aSongNumLoadAndStart(u32 songNum) {
    if (songNum < 0x1ea) {
        void *handle;
        s32 index = songNum - 0x190;
        u8 loaded = 0;

        if (m4aSoundWork.sequenceBitmap != NULL && m4aSoundWork.waveId < 0x1ea) {
            u8 byte = m4aSoundWork.sequenceBitmap[index / 8];
            u8 mask = 1 << (index % 8);
            if (byte & mask) {
                loaded = 1;
            }
        }
        Knife_Sound_DataManager_loadSequence(m4aSoundWork.dataManager, index, m4aSoundWork.heap);
        handle = Knife_Sound_ArchivePlayer_startSequence(m4aSoundWork.archivePlayer, 0, index);
        if (handle == NULL) {
            return;
        }
        if (!((KnifeSoundSequenceHandle *)handle)->isValid()) {
            return;
        }
        ((KnifeSoundSequenceHandle *)handle)->id = songNum;
        if (loaded) {
            SndVoicePool_SetPaused(0, 1);
            m4aSoundWork.flags |= 1;
        }
        if (Knife_Sound_SequenceHandle_getPlayerNumber(handle) == 0) {
            m4aSoundWork.waveId = songNum;
        }
    } else {
        u16 group = songNum - 0x1ea;

        Knife::File::System::allocGroup(group);
        while (!m4aLoadingCheck(songNum)) {
            OS_YieldThread();
        }
        if (m4aSoundWork.records[group * 2].stereo == 0) {
            Knife::Sound::WaveHandle *handle = (Knife::Sound::WaveHandle *)Knife_Sound_System_getWaveHandle(0);
            handle->finalize();
            Knife_Sound_Handle_reset(handle);
            u16 index = group * 2;

            BOOL started = handle->play((NNSSndWaveFormat)m4aSoundWork.records[index].format,
                                        knifeFileSlotInfos[index].waveData, 1, m4aSoundWork.records[index].loopStart,
                                        m4aSoundWork.records[index].loopEnd, m4aSoundWork.records[index].loopCount,
                                        m4aSoundWork.records[index].volume, m4aSoundWork.records[index].pitch, 0x40);
            if (!started) {
                return;
            }
            handle->id = songNum;
            m4aSoundWork.waveId = songNum;
            knifeFileSlotInfos[index].registered = 0;
        } else {
            BOOL started[2];

            for (u16 i = 0; i < 2; i++) {
                Knife::Sound::WaveHandle *handle = (Knife::Sound::WaveHandle *)Knife_Sound_System_getWaveHandle(i);
                handle->finalize();
                Knife_Sound_Handle_reset(handle);
                u16 index = i + group * 2;
                Knife::File::FileRecord *record = &m4aSoundWork.records[index];

                started[i] = handle->play((NNSSndWaveFormat)record->format, knifeFileSlotInfos[index].waveData, 1,
                                          record->loopStart, record->loopEnd, record->loopCount, record->volume,
                                          record->pitch, i * 127);
                handle->id = songNum;
                knifeFileSlotInfos[index].registered = 0;
            }
            if (started[0] && started[1]) {
                m4aSoundWork.waveId = songNum;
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
        m4aSoundWork.waveId = 0;
        return;
    }
    handle = Knife_Sound_System_findHandle(songNum);
    if (handle == NULL) {
        return;
    }
    if (Knife_Sound_SequenceHandle_getPlayerNumber(handle) == 0) {
        m4aSoundWork.waveId = 0;
    }
    Knife_Sound_Handle_stop(handle, 0, 0);
}

// m4aMPlayAllStop (0x0208d5b4): stops every sound and clears the pending wave id
void m4aMPlayAllStop(void) {
    Knife_Sound_System_fwd_08c630();
    m4aSoundWork.waveId = 0;
}

extern "C" void Knife_Sound_System_pause(s32 pause);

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
    KnifeSoundWaveHandle *wave;
    s32 notPlaying;
    s32 waveIndex;

    level = (arg & 0xfff) << 4;
    if (songNum >= 0x1ea && songNum < 0x1f4) {
        waveIndex = songNum - 0x1ea;
        notPlaying = 1;
        for (i = 0; i < 2; i++) {
            slot = i + waveIndex * 2;
            wave = Knife_Sound_System_getWaveHandle(i);
            if (songNum == ((Knife::Sound::WaveHandle *)wave)->id) {
                Knife_Sound_Handle_volume(wave, m4aSoundWork.records[slot].volume, level);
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

// m4aSongNumSetParam (0x0208d7c8): sets the parameter of both wave slots (numbers 0x1ea to 0x1f3) or of the song handle.
// The second argument is not read.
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

// m4aSongNumIsPlaying (0x0208d8a4): whether the song with the given number is playing. Wave numbers 0x1ea to 0x1f3 check
// the first wave slot.
u32 m4aSongNumIsPlaying(u16 songNum) {
    Knife::Sound::WaveHandle *wave;
    void *handle;

    if (songNum >= 0x1ea && songNum < 0x1f4) {
        wave = (Knife::Sound::WaveHandle *)Knife_Sound_System_getWaveHandle(0);
        if (wave->isValid() != 0) {
            if (songNum == *(s32 *)((u8 *)wave + 0x4)) {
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
    return MPlayGetVolume(m4aSoundWork.waveId);
}

// m4aMusicSetVolume (0x0208d944): sets the parameter of the current wave song (tail call of m4aSongNumSetParam)
extern "C" void m4aMusicSetVolume(u16 a, u16 b);
void m4aMusicSetVolume(u16 a, u16 b) {
    m4aSongNumSetParam(m4aSoundWork.waveId, a, b);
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

// loadFile (0x0208d9c4): reads a whole file into memory from the EL global area, aligned as given. The size goes to *size;
// returns the block, or NULL when the file cannot be opened or read in full.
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
