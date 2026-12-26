#include "engine/functions.h"
#include "engine/res_player_api.h"
#include "global.h"
#include "types.h"
#include "engine/table_entry.h"
#include "engine/table_set_api.h"

// TODO(headers): this declaration of ResPlayer_SeekAndRefresh differs from the shared one;
// see the header restructure report.
extern "C" void ResPlayer_SeekAndRefresh(void *entry, s32 value);

// table_set: functions ResPlayerPool_advance (0x020bc280) and ResPlayerPool_seek (0x020bc2a8), provisional names. Each looks the
// index up with ResPlayerPool_getPlayer and passes value to its own setter (ResPlayer_AdvanceAndRefresh and ResPlayer_SeekAndRefresh).

// ResPlayerPool_advance(self, index, value) (0x020bc280, provisional name): 0 when there is no entry, otherwise sets the
// entry through ResPlayer_AdvanceAndRefresh and returns 1
s32 ResPlayerPool_advance(u8 *self, s32 index, s32 value) {
    void *entry;

    entry = ResPlayerPool_getPlayer(self, index);
    if (entry == NULL) {
        return 0;
    }
    ResPlayer_AdvanceAndRefresh(entry, value);
    return 1;
}

// ResPlayerPool_seek(self, index, value) (0x020bc2a8, provisional name): the same with ResPlayer_SeekAndRefresh
s32 ResPlayerPool_seek(u8 *self, s32 index, s32 value) {
    void *entry;

    entry = ResPlayerPool_getPlayer(self, index);
    if (entry == NULL) {
        return 0;
    }
    ResPlayer_SeekAndRefresh(entry, value);
    return 1;
}
