#include "engine/functions.h"
#include "engine/sound/sndstate_entries_api.h"
#include "knife/sound/knifesound_player.h"


// NNS_SndArcLoadGroup (0x020c0c28): TRUE when running the sound state entries for the id and value reports 0
BOOL NNS_SndArcLoadGroup(u32 id, u32 value) {
    return NNSi_SndArcLoadGroup(id, value) == 0;
}
