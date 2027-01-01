// NNS_G2dMakeCellToOams (0x020c40a4, size 0x364), NNS_G2dMakeCellToOams of the NITRO-System 2D library.
#include "engine/cell_to_oams.h"
#include "global.h"
#include "types.h"

// Width and height of an OBJ in pixels, by shape (square, horizontal, vertical) and size.
const u16 objHeightTable[][4] = {{8, 16, 32, 64}, {8, 8, 16, 32}, {16, 32, 32, 64}};
const u16 objWidthTable[][4] = {{8, 16, 32, 64}, {16, 32, 32, 64}, {8, 8, 16, 32}};

static inline s32 G2_GetOBJEffect(const GXOamAttr *oam) {
    s32 effect = oam->attr01 & 0x300;
    if (effect != 0x100 && effect != 0x300) {
        effect |= oam->attr01 & 0x30000000;
    }
    return effect;
}

static inline s32 G2_GetOBJShape(const GXOamAttr *oam) {
    return oam->attr01 & 0xc000c000;
}

static inline s32 GetOamSizeX(const s32 *shape) {
    return objWidthTable[(*shape & 0xc000) >> 14][(*shape & 0xc0000000) >> 30];
}

static inline s32 GetOamSizeY(const s32 *shape) {
    return objHeightTable[(*shape & 0xc000) >> 14][(*shape & 0xc0000000) >> 30];
}

static inline void G2_SetOBJEffect(GXOamAttr *oam, s32 effect, s32 rsParam) {
    if (effect != 0x100 && effect != 0x300) {
        oam->attr01 = (oam->attr01 & 0xc1fffcff) | effect;
    } else {
        oam->attr01 = (oam->attr01 & 0xc1fffcff) | effect | (rsParam << 25);
    }
}

static inline void G2_SetOBJPosition(GXOamAttr *oam, s32 x, s32 y) {
    oam->attr01 = (oam->attr01 & 0xfe00ff00) | (y & 0xff) | ((x & 0x1ff) << 16);
}

static inline void MTX_MultVec22(const NNSG2dFVec2 *src, const MtxFx22 *mtx, NNSG2dFVec2 *dst) {
    NNSG2dFVec2 tmp;
    NNSG2dFVec2 *p = dst;

    if (src == dst) {
        p = &tmp;
    }

    p->x = (s32)(((s64)mtx->_10 * src->y + 0x1000 + (s64)mtx->_00 * src->x) >> 12);
    p->y = (s32)(((s64)mtx->_11 * src->y + 0x1000 + (s64)mtx->_01 * src->x) >> 12);
    if (p == &tmp) {
        *dst = tmp;
    }
}

static inline s32 GetCellOamX(const GXOamAttr *oam) {
    s32 x = (s16)((oam->attr01 & 0x1ff0000) >> 16);
    if (x > 0xff) {
        x = (s16)(x | 0xff00);
    }
    return x;
}

static inline s32 GetCellOamY(const GXOamAttr *oam) {
    s32 y = oam->attr01 & 0xff;
    if (y > 0x7f) {
        y = (s16)(y | 0xff00);
    }
    return y;
}

static inline void CopyCellAsOamAttr(const NNSG2dCellData *cell, u16 index, GXOamAttr *dst) {
    const NNSG2dCellOAMAttrData *src = cell->pOamAttrArray + index;
    dst->attr0 = src->attr0;
    dst->attr1 = src->attr1;
    dst->attr2 = src->attr2;
}

// An affine OBJ turns around its centre, not around its top left corner: moves the position by the difference. A double
// size OBJ starts half its size further to the left and up.
static inline void AdjustCenter(NNSG2dFVec2 *pos, const MtxFx22 *mtx, const GXOamAttr *oam, BOOL doubleAffine) {
    s32 shape = G2_GetOBJShape(oam);
    s32 halfWidth = GetOamSizeX(&shape) >> 1;
    s32 halfHeight = GetOamSizeY(&shape) >> 1;

    s32 centerX = halfWidth << 12;
    s32 x = pos->x;
    s32 dx = -centerX;
    dx += mtx->_00 * halfWidth;
    dx += mtx->_10 * halfHeight;
    x += dx;
    pos->x = x;

    s32 centerY = halfHeight << 12;
    s32 y = pos->y;
    s32 dy = -centerY;
    dy += mtx->_01 * halfWidth;
    dy += mtx->_11 * halfHeight;
    y += dy;
    pos->y = y;

    if (doubleAffine) {
        pos->x -= centerX;
        pos->y -= centerY;
    }
}

// NNS_G2dMakeCellToOams (0x020c40a4): writes the OBJs of a cell as OAM entries. With a matrix, the positions are transformed
// and the entries become affine OBJs that use the parameters at affineIndex; baseTrans moves the whole cell.
u16 NNS_G2dMakeCellToOams(GXOamAttr *dstOams, u16 numDstOams, const NNSG2dCellData *cell, const MtxFx22 *mtx,
                  const NNSG2dFVec2 *baseTrans, u16 affineIndex, BOOL doubleAffine) {
    u16 numOams = numDstOams < cell->numOAMAttrs ? numDstOams : cell->numOAMAttrs;
    u16 i;
    GXOamAttr *oam;

    for (i = 0; i < numOams; i++) {
        oam = &dstOams[i];
        CopyCellAsOamAttr(cell, i, oam);
        if (mtx != NULL || baseTrans != NULL) {
            NNSG2dFVec2 pos;

            pos.x = GetCellOamX(oam) << 12;
            pos.y = GetCellOamY(oam) << 12;
            if (mtx != NULL) {
                s32 effect;
                BOOL isDouble;

                if (G2_GetOBJEffect(oam) == 0x300) {
                    s32 shape = G2_GetOBJShape(oam);
                    pos.x += GetOamSizeX(&shape) << 11;
                    pos.y += GetOamSizeY(&shape) << 11;
                }
                effect = doubleAffine ? 0x300 : 0x100;
                isDouble = (effect == 0x300);
                MTX_MultVec22(&pos, mtx, &pos);
                G2_SetOBJEffect(oam, effect, affineIndex);
                AdjustCenter(&pos, mtx, oam, isDouble);
            }
            if (baseTrans != NULL) {
                pos.x += baseTrans->x;
                pos.y += baseTrans->y;
            }
            G2_SetOBJPosition(oam, (pos.x + 0x800) >> 12, (pos.y + 0x800) >> 12);
        }
    }
    return numOams;
}
