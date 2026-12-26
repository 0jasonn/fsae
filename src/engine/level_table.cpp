#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "engine/level_table_api.h"

// level_table: functions DrawInfo_getFont (0x020b70c0) and ResourceAccessor_dtor (0x020b70e4), both matching.

// DrawInfo_getFont(self, fontSize) (0x020b70c0, provisional name): the font for a text box: entry 2 of the font table
// at +0x18 for sizes below 0x10, entry 1 for 0x10 and entry 0 above it
void *DrawInfo_getFont(void *self, u32 fontSize) {
    u32 index;
    void **table;

    index = 1;
    if (fontSize < 0x10) {
        index = 2;
    } else {
        if (fontSize > 0x10) {
            index = 0;
        }
    }
    table = *(void ***)((u8 *)self + 0x18);
    return table[index];
}

// ResourceAccessor_dtor(self) (0x020b70e4, provisional name): does nothing
void ResourceAccessor_dtor(void *self) {
}

// level_table_2: function ResourceAccessor_deletingDtor (0x020b70e8), matching. It follows ResourceAccessor_dtor, the empty destructor of the
// class ResourceAccessor, and frees the block through operator delete.

// ResourceAccessor_deletingDtor(self) (0x020b70e8, provisional name): deleting destructor of ResourceAccessor, returns self
void *ResourceAccessor_deletingDtor(void *self) {
    operator delete(self);
    return self;
}
