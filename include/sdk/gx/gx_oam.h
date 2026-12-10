#ifndef SDK_GX_GX_OAM_H
#define SDK_GX_GX_OAM_H

#include "types.h"

// One 8-byte OAM slot: the last halfword is a rotation/scaling parameter.
typedef struct GXOamAttr {
    union {
        u32 attr01;
        struct {
            u16 attr0;
            u16 attr1;
        };
    };
    u16 attr2;
    s16 affine;
} GXOamAttr;

#endif
