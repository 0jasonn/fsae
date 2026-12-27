#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Actor ssel_tobira: a door (tobira) of the stage select.

// Action table of ssel_tobira, sselTobiraTable
extern const EntityFunc sselTobiraTable[];

// Runs the handler of the current action.
void ssel_tobira(Entity *e) {
    sselTobiraTable[e->action](e);
}
