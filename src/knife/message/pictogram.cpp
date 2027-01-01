#include "global.h"
#include "knife/message/pictogram.h"
#include "engine/clz.h"

// PictogramRenderer: draws the pictograms of the texts as OBJs, one OAM entry for each.

using namespace Knife::Message;

PictogramRenderer::PictogramRenderer() {
    oam = NULL;
    count = 0;
    MI_CpuFill8(&charInfo, 0, sizeof(charInfo));
    MI_CpuFill8(usedBits, 0, sizeof(usedBits));
}

PictogramRenderer::~PictogramRenderer() {
}

// PictogramRenderer::assignOam(GXOamAttr*, int) (0x020a48e4): stores the OAM buffer and the count (0 to 0x80), then
// clears
void PictogramRenderer::assignOam(GXOamAttr *oamBuf, s32 pictCount) {
    if (pictCount < 0) {
        pictCount = 0;
    }
    if (pictCount > 0x80) {
        pictCount = 0x80;
    }
    oam = oamBuf;
    count = pictCount;
    clearAllPictogram();
}

// PictogramRenderer::setCharInfo(PictCharInfo const*) (0x020a4904): copies the character info, then clears
void PictogramRenderer::setCharInfo(const PictCharInfo *info) {
    MI_CpuCopy8(info, &charInfo, sizeof(PictCharInfo));
    clearAllPictogram();
}

// PictogramRenderer::clearAllPictogram() (0x020a4928): clears every pictogram of the buffer
void PictogramRenderer::clearAllPictogram(void) {
    s32 i;

    if (oam == NULL) {
        return;
    }
    for (i = 0; i < count; i++) {
        clearPictogram(i);
    }
}

// PictogramRenderer::clearPictogram(int) (0x020a4968): hides the OAM entry and clears its used bit
void PictogramRenderer::clearPictogram(s32 index) {
    u32 *attr;

    if (oam == NULL) {
        return;
    }
    attr = (u32 *)&oam[index];
    *attr = (*attr & 0xc1fffcff) | 0x200;
    usedBits[index / 32] &= ~(1u << (index % 32));
}

// Sets up a 16x16 OBJ for pictogram id at (x, y) with the given priority in the first free OAM entry. Returns the entry
// index, or -1 without an OAM buffer or a free entry.
s32 PictogramRenderer::renderPictogram(PictogramID id, int x, int y, int priority) {
    if (!oam) {
        return -1;
    }
    int index = findEmptyIndex();
    if (index < 0) {
        return -1;
    }
    GXOamColorMode color = GX_OAM_COLORMODE_16;
    if (charInfo.entries[id].colorMode) {
        color = GX_OAM_COLORMODE_256;
    }
    G2_SetOBJAttr(&oam[index], x, y, priority, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0, (GXOamShape)0x40000000,
                  color, charInfo.entries[id].charNo, charInfo.entries[id].palette, 0);
    usedBits[index / 32] |= 1u << (index % 32);
    return index;
}

// PictogramRenderer::findEmptyIndex() const (0x020a4a80): index of the first pictogram whose used bit is clear
// (the lowest clear bit of the first word that is not full), or -1 when all are used
s32 PictogramRenderer::findEmptyIndex(void) const {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (usedBits[i] != 0xffffffff) {
            u32 inv = ~usedBits[i];

            return 32 - CountLeadingZeros(~inv & (inv - 1)) + i * 32;
        }
    }
    return -1;
}
