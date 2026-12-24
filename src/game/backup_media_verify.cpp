#include "engine/functions.h"
#include "game/rankingsave.h"
#include "engine/backup_media.h"
#include "game/savemedia.h"
#include "global.h"

// Knife_mediaVerify (0x0205657c): verifies the eight-byte blocks of a save file against the data; 1 on the first
// difference. `slot` is the start offset in bytes and `size` the length in bytes.
s32 Knife_mediaVerify(u16 slot, const u32 *data, s32 size) {
    size /= 8;
    slot >>= 3;
    s32 count = size;
    size--;
    if (count > 0) {
        do {
            if (VerifySaveBufferDword(slot, (u16 *)data) != 0) {
                return 1;
            }
            slot++;
            data += 2;
        } while (size-- > 0);
    }
    return 0;
}
