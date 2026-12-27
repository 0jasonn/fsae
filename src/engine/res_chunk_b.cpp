#include "engine/functions.h"
#include "global.h"
#include "engine/res_chunk_b_api.h"

// NNS_G2dGetAnimSequenceByIdx (NitroSystem library): the entry at index when index is below the count at +0 (entries
// are 0x10 bytes from the base at +4), otherwise 0.
ResAnimSequence *NNS_G2dGetAnimSequenceByIdx(KnbaBankHeader *bank, u32 index) {
    if (bank->sequenceCount > index) {
        return &bank->sequences[index];
    }
    return NULL;
}

// ResTable_GetEnd (ResTable_GetEnd, provisional name): the end of the entries. Entries are 0x10 bytes when bit 0 of the
// flags at +2 is set, 8 bytes otherwise.
u8 *ResTable_GetEnd(NNSG2dCellDataBank *bank) {
    u16 count;
    u8 *base;

    if (bank->cellBankAttr & 1) {
        count = bank->numCells;
        base = (u8 *)bank->cells;
        return base + (count << 4);
    }
    count = bank->numCells;
    base = (u8 *)bank->cells;
    return base + (count << 3);
}

// ResTable_LookupFrom8 (ResTable_LookupFrom8, provisional name): looks up the table from the body at +8 through ResTable_Relocate.
extern "C" void *ResTable_Relocate(u8 *body);
void *ResTable_LookupFrom8(u8 *table) {
    return ResTable_Relocate(table + 8);
}
