#include "engine/functions.h"
#include "types.h"
#include "sdk/std/std_snprintf_api.h"
#include "sdk/std/std_string.h"
#include "engine/fs_dirfile_api.h"
#include "engine/resource_accessor.h"

// ntmv::m2d::ArcResourceAccessor: builds the path of a resource from the root directory, an optional variant directory,
// the type and the name, and looks the file up. (Provisional function names.)

// ResourcePath_find (0x020b7154): writes <root>/<type>/<name> to dst and returns the file, NULL if there is none
void *ResourcePath_find(char *dst, s32 size, const char *rootDir, u32 type, const char *name) {
    char typeName[5];

    ResourceType_toString(typeName, type);
    STD_TSNPrintf(dst, size, "%s/%s/%s", rootDir, typeName, name);
    return Fs_GetDirFileOffset(dst);
}

// ResourcePath_findVariant (0x020b71ac): the same with <root>/<type>/<variant>/<name>
void *ResourcePath_findVariant(char *dst, s32 size, const char *rootDir, u32 type, u16 variant, const char *name) {
    char typeName[5];
    char variantName[3];

    ResourceType_toString(typeName, type);
    ResourceVariant_toString(variantName, variant);
    STD_TSNPrintf(dst, size, "%s/%s/%s/%s", rootDir, typeName, variantName, name);
    return Fs_GetDirFileOffset(dst);
}

// The constructor (0x020b7218): no variant directory, not attached
void *ArcResourceAccessor_ctor(void *selfv) {
    ArcResourceAccessor *self = (ArcResourceAccessor *)selfv;

    ResourceAccessor_ctor(self);
    *(void **)self = &_ZTVN4ntmv3m2d19ArcResourceAccessorE[2];
    self->variant = 0;
    self->isAttached = 0;
    return self;
}

// ArcResourceAccessor_attach(self, name) (0x020b7248): sets the root directory (up to 0x7f bytes)
s32 ArcResourceAccessor_attach(void *selfv, const char *name) {
    ArcResourceAccessor *self = (ArcResourceAccessor *)selfv;

    self->isAttached = 1;
    STD_CopyLString(self->rootDir, name, sizeof(self->rootDir));
    return 1;
}

namespace ntmv {
namespace m2d {

// Finds a file that all variants share (0x020b7268).
void *ArcResourceAccessor::findCommon(u32 type, const char *name) {
    return ResourcePath_find(path, sizeof(path), rootDir, type, name);
}

// Finds a file of the variant, if one is set (0x020b728c).
void *ArcResourceAccessor::find(u32 type, const char *name) {
    if (variant != 0) {
        return ResourcePath_findVariant(path, sizeof(path), rootDir, type, variant, name);
    }
    return ResourcePath_find(path, sizeof(path), rootDir, type, name);
}

// Sets the two character code of the variant directory (0x020b72e0).
void ArcResourceAccessor::setVariant(u16 newVariant) {
    variant = newVariant;
}

// Returns whether the file exists, for the given variant or (0) without one (0x020b72ec).
BOOL ArcResourceAccessor::exists(u32 type, u16 otherVariant, const char *name) {
    void *file;

    if (otherVariant != 0) {
        file = ResourcePath_findVariant(path, sizeof(path), rootDir, type, otherVariant, name);
    } else {
        file = ResourcePath_find(path, sizeof(path), rootDir, type, name);
    }
    return file != NULL;
}

// The destructor (0x020b7348)
void *ArcResourceAccessor::dtor() {
    ResourceAccessor_baseDtor(this);
    return this;
}

// The deleting destructor (0x020b735c)
void *ArcResourceAccessor::deletingDtor() {
    ResourceAccessor_baseDtor(this);
    operator delete(this);
    return this;
}

}
}
