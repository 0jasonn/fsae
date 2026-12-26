#include "global.h"
#include "types.h"
#include "sdk/os/dc_cache.h"
#include "sdk/snd/snd_work.h"

// SND_GetPlayerStatus() (0x0201b79c): bit mask of the sequence players that are running, from the ARM7's shared block.
u32 SND_GetPlayerStatus(void) {
    DC_InvalidateRange(&SNDi_SharedWork->playerStatus, 4);
    return SNDi_SharedWork->playerStatus;
}

// SND_GetChannelStatus() (0x0201b7c4): bit mask of the busy hardware channels.
u16 SND_GetChannelStatus(void) {
    DC_InvalidateRange(&SNDi_SharedWork->channelStatus, 2);
    return SNDi_SharedWork->channelStatus;
}
