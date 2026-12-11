#include "engine/functions.h"
#include "global.h"
#include "types.h"
#define m4aSongNumContinue m4aSongNumContinue_header_decl
#include "engine/sound/m4a.h"
#undef m4aSongNumContinue
#include "engine/sound/m4a_vsync_api.h"
#include "knife/sound/knife_sound_4.h"

// m4a.h declares m4aSongNumContinue with a u32 first parameter; the ROM takes the u16 the callers pass.
extern "C" u32 m4aSongNumContinue(u16 songNum, u32 arg);

// Module m4a (song helpers after the driver): m4aSongNumStop, m4aMPlayAllStop, SoundNop_0208d5d0, func_0208d5d4,
// SoundVSyncOff_rev01, SoundVSyncOn_rev01, m4aSongNumStartOrContinue, m4aSongNumSetVolume, m4aSongNumContinue,
// m4aSongNumSetPlayerValue, m4aSongNumSetParam, MPlayGetVolume, m4aSongNumIsPlaying, GX_GetSizeOfOBJ,
// m4aMusicSetVolume, m4aEnterManual, m4aEnterManualAlias, m4aSoundResume, loadFile.

// m4aSongNumStop (0x0208d52c): stops the song with the given number. Numbers 0x1ea to 0x1f3 stop both wave slots;
// other numbers stop their handle, and clear the pending wave id when the handle has no player number.
void m4aSongNumStop(u16 songNum) {
    s32 i;
    void *handle;

    if (songNum >= 0x1ea && songNum < 0x1f4) {
        for (i = 0; i < 2; i++) {
            Knife_Sound_Handle_stop(Knife_Sound_System_getWaveHandle(i), 0, 0);
        }
        ((M4aSoundTable *)&data_02176238)->waveId = 0;
        return;
    }
    handle = Knife_Sound_System_findHandle(songNum);
    if (handle == NULL) {
        return;
    }
    if (Knife_Sound_SequenceHandle_getPlayerNumber(handle) == 0) {
        ((M4aSoundTable *)&data_02176238)->waveId = 0;
    }
    Knife_Sound_Handle_stop(handle, 0, 0);
}

// m4aMPlayAllStop (0x0208d5b4): stops every sound and clears the pending wave id
void m4aMPlayAllStop(void) {
    Knife_Sound_System_fwd_08c630();
    ((M4aSoundTable *)&data_02176238)->waveId = 0;
}

extern "C" void Knife_Sound_System_pause(s32 pause);

// SoundNop_0208d5d0 (0x0208d5d0): does nothing
void SoundNop_0208d5d0(void) {
}

// func_0208d5d4 (0x0208d5d4): does nothing; declared in functions.h
void func_0208d5d4(void) {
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
u32 m4aSongNumStartOrContinue(u16 songNum) {
    if (m4aSongNumIsPlaying(songNum) != 0) {
        return m4aSongNumContinue(songNum, 0);
    }
    return m4aSongNumStart(songNum);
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
// not playing. m4a.h declares it with a u32 first parameter; the ROM takes the u16 the callers pass (proposed: u16).

u32 m4aSongNumContinue(u16 songNum, u32 arg) {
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
            if (songNum == *(s32 *)((u8 *)wave + 4)) {
                Knife_Sound_Handle_volume(wave, ((M4aRecord *)((M4aSoundTable *)&data_02176238)->records)[slot].field10, level);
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

// GX_GetSizeOfOBJ (0x0208d92c): the volume of the current wave song (tail call of MPlayGetVolume, parked)
extern "C" u16 GX_GetSizeOfOBJ(void);
u16 GX_GetSizeOfOBJ(void) {
    return MPlayGetVolume(((M4aSoundTable *)&data_02176238)->waveId);
}

// m4aMusicSetVolume (0x0208d944): sets the parameter of the current wave song (tail call of m4aSongNumSetParam)
extern "C" void m4aMusicSetVolume(u16 a, u16 b);
void m4aMusicSetVolume(u16 a, u16 b) {
    m4aSongNumSetParam(((M4aSoundTable *)&data_02176238)->waveId, a, b);
}

// m4aEnterManual (0x0208d968): stops the music, updates the sound system and sets the master volume and both wave
// volumes to the maximum
void m4aEnterManual(void) {
    m4aMPlayAllStop();
    Knife_Sound_System_update();
    Menu_SetMasterVolume(0x7f);
    SndTable_SetByte8(0, 0x7f);
    SndTable_SetByte8(1, 0x7f);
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
            func_0208e188(buffer);
            buffer = NULL;
        }
        GzFile_close(file);
    } else {
        return NULL;
    }
    return buffer;
}
