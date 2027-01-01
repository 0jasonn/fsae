#ifndef ENGINE_RESOURCE_ACCESSOR_H
#define ENGINE_RESOURCE_ACCESSOR_H

// The resource access of the layout library ntmv::m2d (class names from the ROM's type information, member names ours).

#include "types.h"

namespace ntmv {
namespace m2d {

// Finds the files of a layout by type (a four character code, the name of the directory) and name. The first two slots are the
// destructors, kept as plain functions.
class ResourceAccessor {
public:
    virtual void *dtor();
    virtual void *deletingDtor();
    virtual void *findCommon(u32 type, const char *name) = 0; // <root>/<type>/<name>
    virtual void *find(u32 type, const char *name) = 0;       // in the directory of the variant when one is set
    virtual void setVariant(u16 newVariant) = 0;              // two character code
    virtual BOOL exists(u32 type, u16 otherVariant, const char *name) = 0;
};

// Finds the files below a root directory of a mounted archive.
class ArcResourceAccessor : public ResourceAccessor {
public:
    virtual void *dtor();
    virtual void *deletingDtor();
    virtual void *findCommon(u32 type, const char *name);
    virtual void *find(u32 type, const char *name);
    virtual void setVariant(u16 newVariant);
    virtual BOOL exists(u32 type, u16 otherVariant, const char *name);

    /* 004 */ char rootDir[0x7f];
    /* 083 */ char path[0x7f]; // the last path that was built
    /* 102 */ u16 variant;     // two character code of an extra directory level, 0 for none
    /* 104 */ u8 isAttached;   // written only
}; // 0x108 bytes

}
}

using ntmv::m2d::ArcResourceAccessor;
using ntmv::m2d::ResourceAccessor;

// The vtables (the first slot is entry 2)
extern "C" void *_ZTVN4ntmv3m2d16ResourceAccessorE[];
extern "C" void *_ZTVN4ntmv3m2d19ArcResourceAccessorE[];

extern "C" {
void ResourceAccessor_ctor(void *self);
void ResourceAccessor_baseDtor(void *self);
void ResourceType_toString(char *dst, u32 type);
void ResourceVariant_toString(char *dst, s32 variant);
void *ResourcePath_find(char *dst, s32 size, const char *rootDir, u32 type, const char *name);
void *ResourcePath_findVariant(char *dst, s32 size, const char *rootDir, u32 type, u16 variant, const char *name);
void *ArcResourceAccessor_ctor(void *self);
s32 ArcResourceAccessor_attach(void *self, const char *name);
}

#endif
