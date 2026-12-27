#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "sdk/pm/pm.h"
#include "sdk/snd/snd_command.h"
#include "engine/sound/sndsys_api.h"
#include "sdk/snd/snd_channel.h"

// The main part of the sound library (NNS_Snd): setup, per-frame update, master volume and pan, stopping everything,
// the driver info buffers and the sleep callbacks. The state is sndSysState (a byte at +0, the initialized flag at +4,
// the in-init flag at +0xc and two callback slots at +0x10 and +0x20).

extern "C" {
void SndSys_PreSleepCallback(void);
void SndVoice_InitAll(void);
void SndChannel_Reset(void);
void SndVoice_UpdateList(void);
void SndCapture_Init(void);
void SndCapture_Update(void);
void SndTrack_UpdateAll(void);
}
void SndSys_PostSleepCallback(s32 a, s32 b, s32 c, s32 d); // C++ linkage, defined below

extern u8 sndPreSleepCallbackInfo[];
extern u8 sndPostSleepCallbackInfo[];

// NNS_SndInit (0x020bf184): sets up the sound library once: SND_Init, the callbacks around sleep mode, the channel
// bookkeeping (SndChannel_Reset), the capture state and the sequence player.
extern "C" void NNS_SndInit(void);
void NNS_SndInit(void) {
    if (sndSysState.initializing != 0) {
        return;
    }
    sndSysState.initializing = 1;
    SND_Init();
    sndSysState.preSleepCallback = (void *)SndSys_PreSleepCallback;
    sndSysState.preSleepArg = 0;
    sndSysState.postSleepCallback = (void *)SndSys_PostSleepCallback;
    sndSysState.postSleepArg = 0;
    PM_PrependPreSleepCallback(sndPreSleepCallbackInfo);
    PM_AppendPostSleepCallback(sndPostSleepCallbackInfo);
    SndChannel_Reset();
    SndCapture_Init();
    SndVoice_InitAll();
    sndSysState.bufferIndex = -1;
    sndSysState.initialized = 1;
}

// NNS_SndMain (0x020bf200): the update of one frame: takes the replies of the sound processor, updates the voices, the
// capture and the streams, and flushes the command queue.
extern "C" void NNS_SndMain(void);
void NNS_SndMain(void) {
    while (SND_RecvCommandReply(0) != 0) {
    }
    SndVoice_UpdateList();
    SndCapture_Update();
    SndTrack_UpdateAll();
    SND_FlushCommand(0);
}

// NNS_SndSetMasterVolume (0x020bf230): sets the master volume.
void NNS_SndSetMasterVolume(s32 volume) {
    SND_SetMasterVolume(volume);
}

// SndMaster_SetPan (0x020bf23c): sets the master pan to the centre when the flag is set, otherwise resets it.
extern "C" void SndMaster_SetPan(s32 enable);
void SndMaster_SetPan(s32 enable) {
    if (enable != 0) {
        SND_SetMasterPan(0x40);
    } else {
        SND_ResetMasterPan();
    }
}

extern "C" {
void NNS_SndPlayerStopSeqAll(s32 arg);
void SndCapture_Stop(void);
void SndTrack_StopAll(s32 value);
}

extern "C" u8 sndDriverInfoBuffer[]; // the two driver buffers, 0x11e0 bytes each

#define SND_DRIVER_BUFFER_SIZE 0x11e0

// NNS_SndStopSoundAll (0x020bf25c): stops all sequences, streams and the capture, clears the surround decay and the
// timers, then flushes the commands and waits for the last one.
void NNS_SndStopSoundAll(void) {
    u32 tag;

    NNS_SndPlayerStopSeqAll(0);
    SndTrack_StopAll(0);
    SndCapture_Stop();
    SNDi_SetSurroundDecay(0);
    SND_StopTimer(0xffff, 0xffff, 0xffff, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}

// SndSys_SwapDriverBuffer: swaps the driver buffer once the last queued command has finished. The first call only reads the
// current buffer and records its tag. Returns 1 when the buffers were swapped.
extern "C" s32 SndSys_SwapDriverBuffer(void);
s32 SndSys_SwapDriverBuffer(void) {
    if (sndSysState.initialized == 0) {
        while (SND_RecvCommandReply(0) != 0) {
        }
        if (SND_IsFinishedCommandTag(sndSysState.commandTag) == 0) {
            return 0;
        }
        if (sndSysState.bufferIndex < 0) {
            sndSysState.bufferIndex = 1;
        }
        SND_ReadDriverInfo(sndDriverInfoBuffer + sndSysState.bufferIndex * SND_DRIVER_BUFFER_SIZE);
        sndSysState.commandTag = SND_GetCurrentCommandTag();
        if (sndSysState.bufferIndex == 0) {
            sndSysState.bufferIndex = 1;
        } else {
            sndSysState.bufferIndex = 0;
        }
        DC_InvalidateRange(sndDriverInfoBuffer + sndSysState.bufferIndex * SND_DRIVER_BUFFER_SIZE, SND_DRIVER_BUFFER_SIZE);
        SND_FlushCommand(0);
        return 1;
    }
    SND_ReadDriverInfo(sndDriverInfoBuffer);
    sndSysState.commandTag = SND_GetCurrentCommandTag();
    sndSysState.initialized = 0;
    return 0;
}

// SndSys_ReadChannelInfoCurrent: reads the channel info from the current driver buffer. Returns 0 when there is no current buffer.
extern "C" s32 SndSys_ReadChannelInfoCurrent(s32 index, void *entry);
s32 SndSys_ReadChannelInfoCurrent(s32 index, void *entry) {
    u8 *table;

    if (sndSysState.bufferIndex < 0) {
        table = 0;
    } else {
        table = sndDriverInfoBuffer + sndSysState.bufferIndex * SND_DRIVER_BUFFER_SIZE;
    }
    if (table == 0) {
        return 0;
    }
    return SND_ReadChannelInfo((const SndChannelWork *)table, index, (SndChannelInfo *)entry);
}

// SndSys_PreSleepCallback (0x020bf3d4, provisional name): called before sleep mode: stops the capture and the timers,
// then flushes the commands and waits for the last one.
extern "C" void SndSys_PreSleepCallback(void);
void SndSys_PreSleepCallback(void) {
    u32 tag;

    SndCapture_BeginSleep();
    SND_StopTimer(0, 0, 0, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}

// SndSys_PostSleepCallback (0x020bf40c, provisional name): called after sleep mode: starts the capture again. The four
// arguments are only passed on because the original is a tail call.
void SndSys_PostSleepCallback(s32 a, s32 b, s32 c, s32 d) {
    SndCapture_EndSleep(a, b, c, d);
}
