// Matching note: The three texture bank tables are const: mwcc hoists their loads above the texBanks store.
#include "sdk/gx/gx_load.h"
#include "sdk/gx/vrambank_api.h"

void GX_BeginLoadTex(void) {
    s32 banks = Vram_ResetBankC();
    data_02129844.texBanks = banks;
    data_02129844.texAddr = data_020cd20c[banks][0] << 12;
    data_02129844.texAddr2 = data_020cd20e[banks][0] << 12;
    data_02129844.texSplitSize = data_020cd210[banks][0] << 12;
}
