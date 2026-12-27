#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "sdk/pm/pm.h"
#include "sdk/snd/snd_command.h"
#include "engine/sound/sndsys_api.h"

// Functions in this file (provisional names): the sound system state at sndSysState (a byte at +0, the initialized
// flag at +4, the in-init flag at +0xc, and two callback slots at +0x10 and +0x20).
//   NNS_SndInit (NNS_SndInit), NNS_SndMain (NNS_SndMain)

extern "C" {
void SndSys_PreSleepCallback(void);
void SndVoice_InitAll(void);
void SndChannel_Reset(void);
void SndVoice_UpdateList(void);
void SndCapture_Init(void);
void SndCapture_Update(void);
void SndTrack_UpdateAll(void);
}
void SndSys_PostSleepCallback(s32 a, s32 b, s32 c, s32 d); // C++, src/game/menu_16.cpp

extern u8 sndPreSleepCallbackInfo[];
extern u8 sndPostSleepCallbackInfo[];

// NNS_SndInit (0x020bf184): sets up the sound system once: SND_Init, the two post exit callbacks, the channel
// bookkeeping (SndChannel_Reset) and the sound helpers.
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

// NNS_SndMain (0x020bf200): waits until the sound command replies are received, runs the shutdown helpers and
// flushes the command queue.
extern "C" void NNS_SndMain(void);
void NNS_SndMain(void) {
    while (SND_RecvCommandReply(0) != 0) {
    }
    SndVoice_UpdateList();
    SndCapture_Update();
    SndTrack_UpdateAll();
    SND_FlushCommand(0);
}
