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

// Bits of attr01, passed as raw values
typedef enum GXOamShape { GXOamShape_DUMMY } GXOamShape;
typedef enum GXOamEffect { GXOamEffect_DUMMY } GXOamEffect;
typedef enum GXOamMode { GX_OAM_MODE_NORMAL } GXOamMode;
typedef enum GXOamColorMode { GX_OAM_COLORMODE_16, GX_OAM_COLORMODE_256 } GXOamColorMode;

// G2_SetOBJAttr of the NitroSDK: packs attributes 0/1 and attribute 2 of one OBJ
static inline void G2_SetOBJAttr(GXOamAttr *oam, int x, int y, int priority, GXOamMode mode, BOOL mosaic,
                                 GXOamEffect effect, GXOamShape shape, GXOamColorMode color, int charName,
                                 int colorParam, int rsParam) {
    oam->attr01 = (((y & 0xff) | ((u32)color << 13)) | (u32)shape) | ((u32)(x & 0x1ff) << 16) |
                  ((u32)mode << 10) | ((u32)mosaic << 12) | (u32)effect | ((u32)rsParam << 25);
    oam->attr2 = (u32)charName | ((u32)priority << 10) | ((u32)colorParam << 12);
}

#endif
