#include "engine/functions.h"
#include "actor/object/tama05.h"

// prtInfoDel (0x0207ea14): clears the parent's child link when it points back at this object (parent kind 3, id 0x13),
// and drops the parent. The empty cases 0x14 and 0x15 keep the compare chain of the original switch.
void prtInfoDel(Entity *e) {
    Entity *parent = e->parent;
    if (parent->objKind == 3) {
        switch (parent->objId) {
        case 0x13:
            if (e == parent->child) {
                parent->child = NULL;
            }
            break;
        case 0x14:
            break;
        case 0x15:
            break;
        }
    }
    e->parent = NULL;
}
