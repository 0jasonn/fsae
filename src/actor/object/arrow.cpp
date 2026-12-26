#include "engine/functions.h"
#include "global.h"
#include "actor/object/arrow.h"
#include "engine/obj_list.h"

// Arrow actor (module arrow). Original names from the debug build.
//   Arrow

extern const EntityFunc arrow_stateTable[];

// Arrow main: runs the state handler for e->action unless the global freeze flag is set, then the common object update.
void Arrow(Entity *e) {
    if (objActionsFrozen == 0) {
        arrow_stateTable[e->action](e);
    }
    func_020857c8(e);
}

