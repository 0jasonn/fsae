#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndsys_api.h"
#include "sdk/snd/snd_command.h"
#include "sdk/snd/snd_channel.h"

extern "C" {
void NNS_SndPlayerStopSeqAll(s32 arg);
void SndCapture_Stop(void);
void SndTrack_StopAll(s32 value);
}


extern "C" u8 sndDriverInfoBuffer[]; // the two driver buffers, 0x11e0 bytes each

#define SND_DRIVER_BUFFER_SIZE 0x11e0

// NNS_SndStopSoundAll: releases the slots, clears the surround decay and the timer, then flushes the commands and waits for
// the last one.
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

// SndSys_PreSleepCallback: sound exit callback (A). Runs SndCapture_BeginSleep, stops the timer, then flushes the commands and waits for
// the last one.
extern "C" void SndSys_PreSleepCallback(void);
void SndSys_PreSleepCallback(void) {
    u32 tag;

    SndCapture_BeginSleep();
    SND_StopTimer(0, 0, 0, 0);
    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}
