#include "global.h"
#include "types.h"
#include "sdk/snd/obj_get38_api.h"
#include "sdk/snd/snd_bank.h"

// Returns the number of waves of the wave archive.
u32 SND_GetWaveDataCount(void *obj) {
    return ((SndWaveArc *)obj)->waveCount;
}
