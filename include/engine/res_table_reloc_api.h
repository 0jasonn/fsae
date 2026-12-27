#ifndef ENGINE_RES_TABLE_RELOC_API_H
#define ENGINE_RES_TABLE_RELOC_API_H

// Functions defined in src/engine/res_table_reloc.cpp.

#include "types.h"
#include "engine/cell_to_oams.h"

extern "C" {
void NNS_G2dUnpackNCE(NNSG2dCellDataBank *bank);
}

#endif
