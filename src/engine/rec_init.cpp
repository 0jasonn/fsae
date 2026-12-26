#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "engine/packed_set_api.h"
#include "engine/rec_init_api.h"
#include "sdk/std/std_string.h"
#include "engine/arc_resource_accessor.h"

// rec_init: function ArcResourceAccessor_attach (0x020b7248), matching.

// ArcResourceAccessor_attach(self, name) (0x020b7248, provisional name): sets the root directory (up to 0x7f bytes)
s32 ArcResourceAccessor_attach(void *self, const void *name) {
    ((ArcResourceAccessor *)self)->isAttached = 1;
    STD_CopyLString((char *)((ArcResourceAccessor *)self)->rootDir, (const char *)name, 0x7f);
    return 1;
}
