#ifndef ENGINE_NNS_G2D_H
#define ENGINE_NNS_G2D_H

// NitroSystem 2D graphics resources: the unpacked data blocks of the binary files and the VRAM proxies (library types).

#include "engine/entity.h"
#include "sdk/gx/gx_types.h"
#include "engine/res_anim.h"

// Character data (CHAR block of an NCGR / NCBR file)
typedef struct NNSG2dCharacterData {
    u16 H;           // 0x00: height in characters or pixels, by the mapping type
    u16 W;           // 0x02
    u32 pixelFmt;    // 0x04: GXTexFmt
    u32 mapingType;  // 0x08: OBJ mapping bits of DISPCNT, 0 for 2D mapping (library spelling)
    u32 characterFmt; // 0x0c
    u32 szByte;      // 0x10
    void *pRawData;  // 0x14: an offset in the file, an address after unpacking
} NNSG2dCharacterData;

// Palette data (PLTT block of an NCLR file)
typedef struct NNSG2dPaletteData {
    GXTexFmt fmt;
    BOOL bExtendedPlt;
    u32 szByte;
    void *pRawData;
} NNSG2dPaletteData;

// Header of the 2D resource files, then their blocks, each with the header below
typedef struct NNSG2dBinaryFileHeader {
    u32 signature;
    u16 byteOrder;
    u16 version;
    u32 fileSize;
    u16 headerSize;  // 0x0c: offset of the first block
    u16 dataBlocks;  // 0x0e: number of blocks
} NNSG2dBinaryFileHeader;

typedef struct NNSG2dBinaryBlockHeader {
    u32 kind;
    u32 size;        // with this header: the distance to the next block
} NNSG2dBinaryBlockHeader;

// Screen data (SCRN block of an NSCR file); szByte bytes of screen entries follow the header
typedef struct NNSG2dScreenData {
    u16 screenWidth;  // 0x00: pixels
    u16 screenHeight; // 0x02
    u16 colorMode;    // 0x04
    u16 screenFormat; // 0x06: text, affine or extended affine
    u32 szByte;       // 0x08
    u32 rawData[1];   // 0x0c
} NNSG2dScreenData;

// Which palettes a compressed palette file holds
typedef struct NNSG2dPaletteCompressInfo {
    u16 numPalette;      // 0x00
    u16 pad_02;
    u16 *pPlttIdxTable;  // 0x04: palette number of each piece
} NNSG2dPaletteCompressInfo;

// Where a character image lies in the VRAM of each engine (index: 0 texture, 1 main OBJ, 2 sub OBJ; -1 when not loaded)
// and its attributes
typedef struct NNSG2dImageProxy {
    s32 baseAddrOfVram[3]; // 0x00
    struct {
        u32 sizeS;         // 0x0c
        u32 sizeT;         // 0x10
        u32 fmt;           // 0x14
        u32 bExtendedPlt;  // 0x18
        u32 plttUse;       // 0x1c
        u32 mappingType;   // 0x20
    } attr;
} NNSG2dImageProxy;

// The same for a palette
typedef struct NNSG2dImagePaletteProxy {
    GXTexFmt fmt;
    BOOL bExtendedPlt;
    s32 baseAddrOfVram[3];
} NNSG2dImagePaletteProxy;

extern "C" {
// Each finds its block in the file, turns the offsets into addresses and stores the block in *out (NULL when missing)
s32 NNS_G2dGetUnpackedCharacterData(void *file, NNSG2dCharacterData **out);
s32 NNS_G2dGetUnpackedBGCharacterData(void *file, NNSG2dCharacterData **out);
s32 NNS_G2dGetUnpackedPaletteData(void *file, NNSG2dPaletteData **out);
s32 NNS_G2dGetUnpackedScreenData(void *file, NNSG2dScreenData **out);
s32 NNS_G2dGetUnpackedCellBank(void *file, NNSG2dCellDataBank **out);
s32 NNS_G2dGetUnpackedAnimBank(void *file, KnbaBankHeader **out);
void NNS_G2dInitImageProxy(NNSG2dImageProxy *image);
void NNS_G2dSetImageLocation(NNSG2dImageProxy *image, u32 type, u32 addr);
void NNS_G2dInitImagePaletteProxy(NNSG2dImagePaletteProxy *palette);
void NNS_G2dSetImagePaletteLocation(NNSG2dImagePaletteProxy *palette, u32 type, u32 addr);
void ObjChar_Load(const NNSG2dCharacterData *data, u32 baseAddr, u32 type, NNSG2dImageProxy *image);
}

#endif
