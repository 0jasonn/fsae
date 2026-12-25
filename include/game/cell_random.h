#ifndef GAME_CELL_RANDOM_H
#define GAME_CELL_RANDOM_H

#include "types.h"

// Random cells of a floor (src/game/cell_random.cpp), C++ linkage: each looks at one cell kind and may replace the cell
void random_baneyuka_set(u16 key, u16 index);  // 0x0204cb20
void random_ochiba_set(u16 key, u16 index);    // 0x0204cb74
void random_rupeemizu_set(u16 key, u16 index); // 0x0204cc40

#endif
