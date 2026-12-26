#ifndef ENGINE_CELL_TO_OAMS_H
#define ENGINE_CELL_TO_OAMS_H

#include "types.h"
#include "sdk/fx/fx.h"
#include "sdk/gx/gx_oam.h"

// Cell data of the NITRO-System 2D library: the OBJs of one cell as attributes 0 to 2.
typedef struct NNSG2dCellOAMAttrData {
    u16 attr0;
    u16 attr1;
    u16 attr2;
} NNSG2dCellOAMAttrData;

typedef struct NNSG2dCellData {
    u16 numOAMAttrs;
    u16 cellAttr;
    const NNSG2dCellOAMAttrData *pOamAttrArray;
} NNSG2dCellData;

typedef struct NNSG2dFVec2 {
    s32 x;
    s32 y;
} NNSG2dFVec2;

#ifdef __cplusplus
extern "C" {
#endif
extern const u16 objWidthTable[][4]; // sprite widths, [shape][size]
extern const u16 objHeightTable[][4]; // sprite heights, [shape][size]

// NNS_G2dMakeCellToOams (0x020c40a4): returns the number of OAM entries written
u16 NNS_G2dMakeCellToOams(GXOamAttr *dstOams, u16 numDstOams, const NNSG2dCellData *cell, const MtxFx22 *mtx,
                  const NNSG2dFVec2 *baseTrans, u16 affineIndex, BOOL doubleAffine);
#ifdef __cplusplus
}
#endif

#endif
