#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/codec.h"

// Dispatches one byte store through the codec record (codecList[2]).
s32 Codec_StoreChar(u8 *target, s32 value) {
    return codecList[2]->store(target, value);
}
