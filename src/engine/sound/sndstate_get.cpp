#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"

// NNS_SndArcGetCurrent: returns the current sound state pointer.
SndArchive *NNS_SndArcGetCurrent(void) {
    return sndArcState.current;
}
