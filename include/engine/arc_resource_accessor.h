#ifndef ENGINE_ARC_RESOURCE_ACCESSOR_H
#define ENGINE_ARC_RESOURCE_ACCESSOR_H

#include "types.h"

// ntmv::m2d::ArcResourceAccessor (name from the ROM's type information, 0x108 bytes): finds files below a root directory
// of a mounted archive. Plain struct form; the interface is the class ResourceAccessor in ui/widget/ntpg_layout.h.
typedef struct ArcResourceAccessor {
    /* 000 */ void *vtable;
    /* 004 */ u8 rootDir[0x7f];
    /* 083 */ u8 path[0x7f];   // the last path that was built
    /* 102 */ u16 variant;     // two character code of an extra directory level, 0 for none
    /* 104 */ u8 isAttached;   // written only
} ArcResourceAccessor;

#endif
