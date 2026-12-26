#include "engine/functions.h"
#include "global.h"
#include "engine/nftr_font_api.h"
#include "engine/res_chunk_d_api.h"
#include "sdk/os/os_terminate.h"

typedef struct NNSG2dBinaryFileHeader {
    u32 signature;
    u16 byteOrder;
    u16 version;
    u32 fileSize;
    u16 headerSize;
    u16 dataBlocks;
} NNSG2dBinaryFileHeader;

static inline BOOL NNSi_G2dIsBinFileSignatureValid(const NNSG2dBinaryFileHeader *header, u32 signature) {
    return header != 0 && header->signature == signature;
}

static inline BOOL NNSi_G2dIsBinFileVersionValid(const NNSG2dBinaryFileHeader *header, u16 version) {
    return header != 0 && header->version >= version;
}

static inline BOOL NNSi_G2dIsBinFileValid(const NNSG2dBinaryFileHeader *header, u32 signature, u16 version) {
    if (header != 0) {
        BOOL valid = NNSi_G2dIsBinFileSignatureValid(header, signature) != 0;
        if (valid) {
            valid = NNSi_G2dIsBinFileVersionValid(header, version) != 0;
        }
        return valid;
    }
    return 0;
}

// NftrFont_Init(obj, self) (0x020c6c30, provisional name): NITRO-System font initialisation. Checks the NFTR file header (versions 1.2, 1.1 and 1.0), relocates the
// file, and stores the body of the FINF block in *self. Version 1.0 files get the glyph block's flags byte cleared.
BOOL NftrFont_Init(u8 *obj, u8 *self) {
    NNSG2dBinaryFileHeader *header;
    u8 *block;
    BOOL oldVersion;

    oldVersion = 0;
    header = (NNSG2dBinaryFileHeader *)obj;
    if (!NNSi_G2dIsBinFileValid(header, 0x4e465452, 0x102)) {
        if (!NNSi_G2dIsBinFileValid(header, 0x4e465452, 0x101)) {
            if (!NNSi_G2dIsBinFileValid(header, 0x4e465452, 0x100)) {
                OS_Terminate();
            }
            oldVersion = 1;
        }
    }
    NftrFont_Relocate(obj);
    block = (u8 *)NNS_G2dFindBinaryBlock(obj, 0x46494e46);
    if (block == 0) {
        *(u8 **)self = 0;
        return 0;
    }
    *(u8 **)self = block + 8;
    if (oldVersion) {
        (*(u8 ***)self)[2][7] = 0;
    }
    return 1;
}
