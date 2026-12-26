#include "global.h"
#include "types.h"
#include "sdk/os/os_kind_terminate_api.h"
#include "sdk/os/os_terminate.h"

// Halfword flags at OSi_ResetFlags: the first halfword is set for kind 0x10, the second for kind 0x20 before OS_Terminate.
typedef struct OsKindFlags {
    u16 first;
    u16 second;
} OsKindFlags;

extern OsKindFlags OSi_ResetFlags;


// Os_TerminateByKind(unused, code) (0x02017008): takes the kind from bits 8 to 14 of code. Kind 0x10 sets the first flag and
// returns; kind 0x20 sets the second flag and terminates; any other kind terminates.
void Os_TerminateByKind(u32 unused, u32 code) {
    u32 kind;

    kind = ((code & 0x7f00) << 8) >> 16;
    if (kind == 0x10) {
        OSi_ResetFlags.first = 1;
        return;
    }
    if (kind == 0x20) {
        OSi_ResetFlags.second = 1;
        OS_Terminate();
        return;
    }
    OS_Terminate();
}
