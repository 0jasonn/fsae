#include "engine/functions.h"
#include "global.h"
#include "knife/message/textrender.h"

// Functions in this file (invented name, the debug build has none):
//   Knife_Message_TextRenderer_getTableValue: reads a word from the 16-byte rows of textRenderer_bgKindTable

extern u8 textRenderer_bgKindTable[]; // table of 16-byte rows

// TextRenderer::getTableValue(int, int) (0x020a5a44): word number index of row
u32 Knife_Message_TextRenderer_getTableValue(s32 index, s32 row) {
    return ((u32 *)(textRenderer_bgKindTable + (row << 4)))[index];
}
