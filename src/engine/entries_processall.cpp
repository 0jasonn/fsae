#include "engine/functions.h"
#include "engine/entry_update_api.h"

extern "C" EntryRec __files[3];

s32 Entries_ProcessAll() {
    s32 result = 0;
    s32 index = 1;
    EntryRec *entry = __files;
    while (entry != NULL) {
        if (entry->flags.mode != 0 && Entry_Update((u8 *)entry) != 0) {
            result = -1;
        }
        if (index < 3) {
            entry = &__files[index++];
        } else {
            entry = NULL;
        }
    }
    return result;
}
