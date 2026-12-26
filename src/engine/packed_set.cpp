#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "engine/packed_set_api.h"

// packed_set: functions ResourceAccessor_baseDtor (0x020b70fc), ResourceAccessor_ctor (0x020b7100), ResourceType_toString (0x020b7110) and
// ResourceVariant_toString (0x020b713c), all matching. resourceAccessorVtable is the vtable that ResourceAccessor_ctor stores.

extern u8 resourceAccessorVtable[];

// ResourceAccessor_baseDtor(self) (0x020b70fc, provisional name): does nothing
void ResourceAccessor_baseDtor(void *self) {
}

// ResourceAccessor_ctor(self) (0x020b7100, provisional name): stores the vtable resourceAccessorVtable in the first word
void ResourceAccessor_ctor(void *self) {
    *(void **)self = resourceAccessorVtable;
}

// ResourceType_toString(self, value) (0x020b7110, provisional name): writes a resource type (four character code) as a string
void ResourceType_toString(void *self, u32 value) {
    u8 *bytes;

    bytes = (u8 *)self;
    bytes[0] = value >> 24;
    bytes[1] = value >> 16;
    bytes[2] = value >> 8;
    bytes[3] = value;
    bytes[4] = 0;
}

// ResourceVariant_toString(self, value) (0x020b713c, provisional name): writes a variant (two character code) as a string
void ResourceVariant_toString(void *self, s32 value) {
    u8 *bytes;

    bytes = (u8 *)self;
    bytes[0] = value >> 8;
    bytes[1] = value;
    bytes[2] = 0;
}
