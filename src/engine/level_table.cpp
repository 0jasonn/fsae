#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/level_table_api.h"

// The font selection of the layout code. (Provisional name.)

// DrawInfo_getFont(self, fontSize) (0x020b70c0, provisional name): the font for a text box: entry 2 of the font table
// at +0x18 for sizes below 0x10, entry 1 for 0x10 and entry 0 above it
void *DrawInfo_getFont(void *self, u32 fontSize) {
    u32 index;
    void **table;

    index = 1;
    if (fontSize < 0x10) {
        index = 2;
    } else {
        if (fontSize > 0x10) {
            index = 0;
        }
    }
    table = *(void ***)((u8 *)self + 0x18);
    return table[index];
}
