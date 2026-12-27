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

// Character data that a cell has loaded when it is shown
typedef struct NNSG2dCellVramTransferData {
    u32 srcDataOffset;
    u32 szByte;
} NNSG2dCellVramTransferData;

typedef struct NNSG2dVramTransferData {
    u32 szByteMax;
    NNSG2dCellVramTransferData *cellTransferData; // one per cell
} NNSG2dVramTransferData;

// Cell bank: the body of the CEBK block of an NCER file (offsets in the file, pointers after NNS_G2dUnpackNCE)
typedef struct NNSG2dCellDataBank {
    u16 numCells;                          // 0x00
    u16 cellBankAttr;                      // 0x02: bit 0: the cells have bounds and are 0x10 bytes long
    NNSG2dCellData *cells;                 // 0x04
    u32 mappingMode;                       // 0x08
    NNSG2dVramTransferData *vramTransfer;  // 0x0c
    void *stringBank;                      // 0x10
    void *extension;                       // 0x14
} NNSG2dCellDataBank;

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
