#ifndef GAME_RANDOMSET_H
#define GAME_RANDOMSET_H

#include "engine/functions.h"
#include "game/srchcells_api.h"

// Random set records (0x0c bytes each, eight of them at randomSetWorks). src/game/floor_init.cpp clears them in
// RandomSetInit; GetCellsInRandomSet searches and fills them.
typedef struct RandomSetWork {
    /* 00 */ u16 *cells;  // block returned by srchCells; NULL marks a free record
    /* 04 */ u16 cell;    // start cell the block was searched from
    /* 06 */ u8 width;
    /* 07 */ u8 height;
    /* 08 */ u16 current; // number of the cell used last, 0 when the record is filled; cells[0] is their number
} RandomSetWork;

extern RandomSetWork randomSetWorks[8];
void RandomSetInit(void);

#endif
