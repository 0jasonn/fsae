#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"

// func_020c05dc: returns the current sound state pointer.
u8 *func_020c05dc(void) {
    return data_021848b0.current;
}
