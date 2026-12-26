#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"

// NNS_SndArcGetCurrent: returns the current sound state pointer.
u8 *NNS_SndArcGetCurrent(void) {
    return data_021848b0.current;
}
