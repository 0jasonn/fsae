#include "engine/functions.h"
#include "global.h"
#include "engine/nns_g2d.h"
#include "engine/oam_ring.h"

// OamRing_GetFreeCount (OamRing_GetFreeCount, provisional name): the number of OBJ slots of the OAM ring that are still free.
extern "C" u16 OamRing_GetFreeCount(u8 *self);
u16 OamRing_GetFreeCount(u8 *self) {
    OamRing *ring = (OamRing *)self;
    u16 last;
    u16 count;
    u32 valid;

    last = ring->end;
    count = ring->cur;
    valid = 0;
    if (count <= last + 1) {
        if (ring->start <= last) {
            valid = 1;
        }
    }
    if (valid != 0) {
        return (u16)(last - count + 1);
    }
    return 0;
}

// NNS_G2dInitImageProxy (0x020c3d44): marks the image as not loaded in any VRAM
void NNS_G2dInitImageProxy(NNSG2dImageProxy *image) {
    s32 i;

    for (i = 0; i < 3; i++) {
        image->baseAddrOfVram[i] = -1;
    }
}

// NNS_G2dSetImageLocation: records the VRAM address of the image for an engine
void NNS_G2dSetImageLocation(NNSG2dImageProxy *image, u32 type, u32 addr) {
    image->baseAddrOfVram[type] = addr;
}

// NNS_G2dInitImagePaletteProxy: marks the palette as not loaded in any VRAM
void NNS_G2dInitImagePaletteProxy(NNSG2dImagePaletteProxy *palette) {
    s32 i;

    for (i = 0; i < 3; i++) {
        palette->baseAddrOfVram[i] = -1;
    }
}

// NNS_G2dSetImagePaletteLocation: records the VRAM address of the palette for an engine
void NNS_G2dSetImagePaletteLocation(NNSG2dImagePaletteProxy *palette, u32 type, u32 addr) {
    palette->baseAddrOfVram[type] = addr;
}
