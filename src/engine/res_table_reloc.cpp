#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/res_chunk_b_api.h"
#include "engine/res_chunk_c_api.h"
#include "engine/res_table_reloc_api.h"

// NNS_G2dUnpackNCE (0x020c2ea8, NitroSystem library): turns the offsets of a cell bank into pointers: the cells, the OBJ
// attributes of each cell (they lie behind the cells), the character transfer data and the extended data.
void NNS_G2dUnpackNCE(NNSG2dCellDataBank *bank) {
    u8 *end;
    NNSG2dCellData *cell;
    NNSG2dVramTransferData *transfer;
    u8 *extension;
    u32 offset;
    u16 i;

    bank->cells = (NNSG2dCellData *)((u32)bank->cells + (u32)bank);
    end = ResTable_GetEnd(bank);
    for (i = 0; i < bank->numCells; i++) {
        cell = NNS_G2dGetCellDataByIdx(bank, i);
        cell->pOamAttrArray = (const NNSG2dCellOAMAttrData *)((u32)cell->pOamAttrArray + (u32)end);
    }
    if (bank->vramTransfer != NULL) {
        transfer = (NNSG2dVramTransferData *)((u32)bank->vramTransfer + (u32)bank);
        bank->vramTransfer = transfer;
        transfer->cellTransferData = (NNSG2dCellVramTransferData *)((u32)transfer->cellTransferData + (u32)transfer);
        bank->vramTransfer = transfer;
    }
    offset = (u32)bank->extension;
    if (offset == 0) {
        return;
    }
    extension = (u8 *)(offset + (u32)bank);
    bank->extension = extension;
    ResTable_LookupFrom8(extension);
}
