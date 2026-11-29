#include "engine/sound/sndarchive_api.h"
extern "C" u8 *CRYPTOi__r_rand_set_default_init_flag(u8 *archive) {
    u8 *previous = data_021848b0.current;
    data_021848b0.current = archive;
    return previous;
}
