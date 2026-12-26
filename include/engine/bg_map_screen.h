#ifndef ENGINE_BG_MAP_SCREEN_H
#define ENGINE_BG_MAP_SCREEN_H

#include "types.h"

// Screen entries of the two map layers (0x80 per row, two rows and two columns per cell), built by MakeMapScreen
extern u16 data_02140fa0[]; // bgBuffLayer1
extern u16 data_02148fa0[]; // bgBuffLayer2
extern u8 data_02150fa0[];  // the next block of 0x8000 bytes: graphics sent to the BG or OBJ VRAM (bg_table, stage select)

#endif
