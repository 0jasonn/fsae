#include "engine/functions.h"
#include "global.h"
#include "engine/sound/snd_seq.h"
#include "sdk/snd/snd_work.h"

// SndVoice_UpdateList: updates every voice of the global list once per frame. A voice that has finished and whose
// track is not in the player status mask is released. Other voices advance their fader, get a new volume from three
// table entries and the current fader value, and apply it when it changed. A voice in state 2 with a finished
// fader is stopped, and a pending start is applied.
extern "C" void SndVoice_UpdateList(void);
void SndVoice_UpdateList(void) {
    u32 status;
    SndVoice *voice;
    SndVoice *next;
    s32 volume;
    s32 minVolume;
    s32 levelB;
    s32 levelC;
    s32 levelA;

    status = SND_GetPlayerStatus();
    voice = (SndVoice *)NNS_FndGetNextListObject(&sndVoiceActiveList, 0);
    if (voice == 0) {
        return;
    }
    minVolume = -0x8000;
    do {
        next = (SndVoice *)NNS_FndGetNextListObject(&sndVoiceActiveList, (u8 *)voice);
        if (voice->finished == 0) {
            if (SND_IsFinishedCommandTag(voice->commandTag) != 0) {
                voice->finished = 1;
            }
        }
        if (voice->finished != 0 && (status & (1 << voice->track)) == 0) {
            SndVoice_Release(voice);
        } else {
            SndFader_Update(&voice->fader);
            levelB = sndDecibelSquareTable[voice->externalVolume];
            levelC = sndDecibelSquareTable[voice->initialVolume];
            levelA = sndDecibelSquareTable[voice->player->volume];
            volume = sndDecibelSquareTable[SndFader_Get(&voice->fader) >> 8];
            volume += levelA + (levelC + levelB);
            if (volume < minVolume) {
                volume = minVolume;
            } else if (volume > 0x7fff) {
                volume = 0x7fff;
            }
            if (volume != voice->volume) {
                SND_SetPlayerVolume(voice->track, volume);
                voice->volume = volume;
            }
            if (voice->state == 2 && SndFader_IsFinished(&voice->fader) != 0) {
                SndVoice_Stop(voice);
            }
            if (voice->startPending != 0) {
                SND_StartPreparedSeq(voice->track);
                voice->startPending = 0;
            }
        }
        voice = next;
    } while (next != 0);
}

// SndVoicePool_Start: starts a voice on a player for a reference. The reference first releases the voice it
// holds. When the player is full, its first voice is stopped if its priority is not above the new one. The new voice is
// queued in the player and linked with the reference both ways.
extern "C" SndVoice *SndVoicePool_Start(SndVoiceRef *ref, s32 pool, s32 priority);
SndVoice *SndVoicePool_Start(SndVoiceRef *ref, s32 pool, s32 priority) {
    SndPlayer *player;
    SndVoice *voice;

    player = &sndPlayerTable[pool];
    if (ref->voice != 0) {
        NNS_SndHandleReleaseSeq((void * volatile *)ref);
    }
    if (player->voiceList.count >= player->playableSeqCount) {
        voice = (SndVoice *)NNS_FndGetNextListObject(&player->voiceList, 0);
        if (voice == 0) {
            return 0;
        }
        if (priority < voice->priority) {
            return 0;
        }
        SndVoice_Stop(voice);
    }
    voice = SndVoice_Allocate(priority);
    if (voice == 0) {
        return 0;
    }
    SndVoice_InsertSorted(&player->voiceList, voice);
    voice->ref = ref;
    ref->voice = voice;
    return voice;
}
