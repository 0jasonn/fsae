#include "global.h"
#include "types.h"
#include "sdk/snd/obj_get38_api.h"

// Returns the word at +0x38 of the object.
u32 SND_GetWaveDataCount(void *obj) {
    return *(u32 *)((u8 *)obj + 0x38);
}
