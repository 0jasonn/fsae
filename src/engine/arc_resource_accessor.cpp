#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/packed_set_api.h"
#include "sdk/std/std_snprintf_api.h"
#include "engine/fs_dirfile_api.h"
#include "engine/rec_format_api.h"
#include "ui/widget/uiobj_init.h"
#include "engine/arc_resource_accessor.h"
#include "ui/widget/pane.h"
#include "engine/rec_init_api.h"
#include "sdk/std/std_string.h"
#include "engine/rec_half_api.h"
#include "engine/packed_reset_api.h"

// ntmv::m2d::ArcResourceAccessor of the layout library (record in engine/arc_resource_accessor.h): builds the path of a
// resource from the root directory, an optional variant directory, the type and the name, and looks the file up.

extern u8 resourcePathFormat[];
extern u8 variantResourcePathFormat[];

// ResourcePath_find (0x020b7154, provisional name): writes <root>/<type>/<name> to dst and returns the file, 0 if there is none
s32 ResourcePath_find(void *dst, s32 size, const u8 *name, u32 value, s32 arg) {
    u8 packed[5];

    ResourceType_toString(packed, value);
    STD_TSNPrintf(dst, size, resourcePathFormat, name, packed, arg);
    return (s32)Fs_GetDirFileOffset(dst);
}

// ResourcePath_findVariant (0x020b71ac, provisional name): the same with <root>/<type>/<variant>/<name>
s32 ResourcePath_findVariant(void *dst, s32 size, const u8 *name, u32 value, u16 half, s32 arg) {
    u8 packed[5];
    u8 packedHalf[3];

    ResourceType_toString(packed, value);
    ResourceVariant_toString(packedHalf, half);
    STD_TSNPrintf(dst, size, variantResourcePathFormat, name, packed, packedHalf, arg);
    return (s32)Fs_GetDirFileOffset(dst);
}

extern u8 arcResourceAccessorVtable[];

// Constructs the accessor: base constructor, vtable, no variant directory, not attached.
void *ArcResourceAccessor_ctor(void *selfv) {
    ArcResourceAccessor *self = (ArcResourceAccessor *)selfv;

    ResourceAccessor_ctor(self);
    self->vtable = arcResourceAccessorVtable;
    self->variant = 0;
    self->isAttached = 0;
    return self;
}

// ArcResourceAccessor_attach(self, name) (0x020b7248, provisional name): sets the root directory (up to 0x7f bytes)
s32 ArcResourceAccessor_attach(void *self, const void *name) {
    ((ArcResourceAccessor *)self)->isAttached = 1;
    STD_CopyLString((char *)((ArcResourceAccessor *)self)->rootDir, (const char *)name, 0x7f);
    return 1;
}

// ArcResourceAccessor_findCommon(rec, value, arg) (0x020b7268, provisional name): ResourcePath_find on the root directory
s32 ArcResourceAccessor_findCommon(void *self, u32 value, s32 arg) {
    ArcResourceAccessor *accessor = (ArcResourceAccessor *)self;
    return ResourcePath_find(accessor->path, sizeof(accessor->path), accessor->rootDir, value, arg);
}

// ArcResourceAccessor_find(rec, value, arg) (0x020b728c, provisional name): ResourcePath_findVariant when the variant is
// not zero, ResourcePath_find otherwise
s32 ArcResourceAccessor_find(void *self, u32 value, s32 arg) {
    ArcResourceAccessor *accessor = (ArcResourceAccessor *)self;
    u16 half;

    half = accessor->variant;
    if (half != 0) {
        return ResourcePath_findVariant(accessor->path, sizeof(accessor->path), accessor->rootDir, value, half, arg);
    }
    return ResourcePath_find(accessor->path, sizeof(accessor->path), accessor->rootDir, value, arg);
}

// ArcResourceAccessor_setVariant(self, value) (0x020b72e0, provisional name): sets the two character code of the variant directory
void ArcResourceAccessor_setVariant(void *self, u32 value) {
    ((ArcResourceAccessor *)self)->variant = value;
}

// ArcResourceAccessor_exists(rec, value, half, arg) (0x020b72ec, provisional name): looks up as ResourcePath_findVariant when
// half is not zero and as ResourcePath_find otherwise; returns whether the file exists
BOOL ArcResourceAccessor_exists(void *self, u32 value, u16 half, s32 arg) {
    ArcResourceAccessor *accessor = (ArcResourceAccessor *)self;
    s32 file;

    if (half != 0) {
        file = ResourcePath_findVariant(accessor->path, sizeof(accessor->path), accessor->rootDir, value, half, arg);
    } else {
        file = ResourcePath_find(accessor->path, sizeof(accessor->path), accessor->rootDir, value, arg);
    }
    return file != 0;
}

// ArcResourceAccessor_dtor(self) (0x020b7348, provisional name): calls ResourceAccessor_baseDtor and returns self
void *ArcResourceAccessor_dtor(void *self) {
    ResourceAccessor_baseDtor(self);
    return self;
}

// ArcResourceAccessor_deletingDtor(self) (0x020b735c, provisional name): deleting destructor of ArcResourceAccessor, returns self
void *ArcResourceAccessor_deletingDtor(void *self) {
    ResourceAccessor_baseDtor(self);
    operator delete(self);
    return self;
}
