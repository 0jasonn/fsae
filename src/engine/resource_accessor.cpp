#include "engine/functions.h"
#include "types.h"
#include "engine/resource_accessor.h"

// ntmv::m2d::ResourceAccessor, the interface of the resource access of the layouts, and the strings of resource types
// and variants. (Provisional function names.)

namespace ntmv {
namespace m2d {

// The destructor (0x020b70e4) does nothing.
void *ResourceAccessor::dtor() {
    return this;
}

// The deleting destructor (0x020b70e8)
void *ResourceAccessor::deletingDtor() {
    operator delete(this);
    return this;
}

}
}

// ResourceAccessor_baseDtor(self) (0x020b70fc): the destructor called from derived classes, does nothing
void ResourceAccessor_baseDtor(void *self) {
}

// ResourceAccessor_ctor(self) (0x020b7100): the constructor
void ResourceAccessor_ctor(void *self) {
    *(void **)self = &_ZTVN4ntmv3m2d16ResourceAccessorE[2];
}

// ResourceType_toString(dst, type) (0x020b7110): writes a resource type (four character code) as a string
void ResourceType_toString(char *dst, u32 type) {
    dst[0] = type >> 24;
    dst[1] = type >> 16;
    dst[2] = type >> 8;
    dst[3] = type;
    dst[4] = 0;
}

// ResourceVariant_toString(dst, variant) (0x020b713c): writes a variant (two character code) as a string
void ResourceVariant_toString(char *dst, s32 variant) {
    dst[0] = variant >> 8;
    dst[1] = variant;
    dst[2] = 0;
}
