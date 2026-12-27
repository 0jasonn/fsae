#include "engine/functions.h"
#include "global.h"
#include "actor/object/objdispatch.h"
#include "engine/entity.h"
#include "engine/obj_list.h"

// Generic object dispatch, 0x02076b24. Runs the entry of objDispatchTable for the object's id, then clears the contact
// flag bit 0x80 that the update has just used.
void objDispatchClearContact(Entity *e) {
    objDispatchTable[e->objId](e);
    e->contactFlags = e->contactFlags & 0x7f;
}

//   objDispatchPutWork (0x02076b50): returns the work to the pool (tail call to PutObjWork).
//   objDispatchAction (0x02076b5c): runs the action of shield_actions for the object, then the shared update.

extern const EntityFunc shield_actions[]; // action table by e->action (shield, staffroll and stage select states)

// Fields of the dispatch that live in the object's Entity::unk_64 array
typedef struct ObjDispatchVars {
    u8 unk_00[0x65];
    u8 delayTimer; // 0x65, counts down to 0 while the action runs (meaning not known yet)
} ObjDispatchVars;

// Removes the object (PutObjWork).
void objDispatchPutWork(Entity *e) {
    PutObjWork(e);
}

// Runs the handler of the current action and draws the object. After action 0 the handler is skipped while object
// actions are frozen; otherwise the delay timer and iframes are counted too.
void objDispatchAction(Entity *e) {
    if (e->action != 0) {
        if (objActionsFrozen == 0) {
            if (VARS(ObjDispatchVars, e)->delayTimer != 0) {
                VARS(ObjDispatchVars, e)->delayTimer--;
            }
            shield_actions[e->action](e);
            if (e->iframes != 0) {
                if ((s8)e->iframes > 0) {
                    e->iframes--;
                } else {
                    e->iframes++;
                }
            }
        }
    } else {
        shield_actions[e->action](e);
    }
    DrawEntity(e);
}
