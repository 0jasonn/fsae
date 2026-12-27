#include "engine/functions.h"
#include "actor/object/block_neta.h"
#include "global.h"

// Block (neta) actor (module block_neta): selects one of its three kinds by type.

// Runs the handler of the block's type (block_neta00, space_key, idoyukaSp). (Provisional name.)
void block_neta_typeDispatch(Entity *e) {
    block_neta_typeActions[e->type](e);
}
