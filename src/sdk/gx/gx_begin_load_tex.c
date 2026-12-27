// Matching note: The three texture bank tables are const: mwcc hoists their loads above the texBanks store.
#include "sdk/gx/gx_load.h"
#include "sdk/gx/vrambank_api.h"

// Takes the texture banks away from the 3D engine and records their addresses for GX_LoadTex.
void GX_BeginLoadTex(void) {
    s32 banks = GX_ResetBankForTex();
    GXi_TexState.texBanks = banks;
    GXi_TexState.texAddr = sTexStartAddrTable[banks][0] << 12;
    GXi_TexState.texAddr2 = sTexStartAddr2Table[banks][0] << 12;
    GXi_TexState.texSplitSize = sTexSplitSizeTable[banks][0] << 12;
}
