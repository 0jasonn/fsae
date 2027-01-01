#ifndef ENGINE_SOUND_SOUND_REQ_H
#define ENGINE_SOUND_SOUND_REQ_H

#include "engine/entity.h"
#include "engine/sound/sound_volume_state.h"

extern u8 soundReqBlocked; // nonzero blocks all sound requests

// Song and music player tables of the sound driver, read when a song is started (src/engine/sound/sound_tables.cpp).
// Both hold one empty entry.
typedef struct Song {
    /* 00 */ const void *header;
    /* 04 */ u16 mplayIndex; // index into mplayTable
    /* 06 */ u16 unk_06;
} Song;
typedef struct MusicPlayer {
    /* 00 */ const void *info;
    /* 04 */ u8 unk_04[8];
} MusicPlayer;
extern const Song songTable[];         // 0x020dd998, indexed by song number
extern const MusicPlayer mplayTable[]; // 0x020dd9a0

extern "C" {
void SoundVSyncOff_rev01(void);
void SoundVSyncOn_rev01(void);
void SoundNop_0208d5d0(const void *entry); // 0x0208d5d0, empty; the caller passes the player info (m4a_vsync_api.h declares it without argument)
}

#endif
