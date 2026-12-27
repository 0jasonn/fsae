#include "engine/functions.h"
#include "global.h"
#include "engine/nftr_font_api.h"
#include "engine/res_chunk_d_api.h"
#include "sdk/os/os_terminate.h"
#include "knife/message/text_box_api.h"
#include "engine/nns_g2d.h"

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
BOOL NftrFont_Init(void *file, NNSG2dFont *self) {
    NNSG2dBinaryFileHeader *header;
    NNSG2dBinaryBlockHeader *block;
    BOOL oldVersion;

    oldVersion = 0;
    header = (NNSG2dBinaryFileHeader *)file;
    if (!NNSi_G2dIsBinFileValid(header, 0x4e465452, 0x102)) {
        if (!NNSi_G2dIsBinFileValid(header, 0x4e465452, 0x101)) {
            if (!NNSi_G2dIsBinFileValid(header, 0x4e465452, 0x100)) {
                OS_Terminate();
            }
            oldVersion = 1;
        }
    }
    NftrFont_Relocate(header);
    block = (NNSG2dBinaryBlockHeader *)NNS_G2dFindBinaryBlock(file, 0x46494e46);
    if (block == NULL) {
        self->data = NULL;
        return 0;
    }
    self->data = (NNSG2dFontResource *)(block + 1);
    if (oldVersion) {
        self->data->bitmap->orientation = 0;
    }
    return 1;
}
