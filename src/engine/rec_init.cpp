#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "engine/packed_set_api.h"
#include "engine/rec_init_api.h"
#include "sdk/std/std_string.h"

// rec_init: function Rec_setName (0x020b7248), matching. arcResourceAccessorVtable is the vtable
// of the record, the name is a 0x7f byte string copied to +4, and flags are at +0x102 (halfword) and +0x104 (byte).

extern u8 arcResourceAccessorVtable[];

// Rec_setName(self, name) (0x020b7248, provisional name): marks the record at +0x104 and copies up to 0x7f bytes of the
// name to +4
s32 Rec_setName(void *self, const void *name) {
    *(u8 *)((u8 *)self + 0x104) = 1;
    STD_CopyLString((char *)self + 4, (const char *)name, 0x7f);
    return 1;
}
