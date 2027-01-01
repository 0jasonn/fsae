#include "engine/functions.h"
#include "global.h"
#include "actor/object/objdispatch.h"
#include "engine/entity.h"
#include "engine/obj_list.h"
#include "actor/object/boots.h"
#include "actor/object/tama11.h"

extern "C" void Boomerang(Entity *e); // thumb
void Sword(Entity *e);
void Arrow(Entity *e);
void Bomb(Entity *e);
void Entity_RunAction(Entity *e);
void Boots(Entity *e);
void Callback_Empty0(void);
void Callback_Empty1(void);
void Callback_Empty2(void);
void Callback_Empty3(void);
void actorDispatch(Entity *e);
void Beam(Entity *e);

// One handler per object id
static EntityFunc objDispatchTable[] = {
    objDispatchPutWork, Sword, Boomerang, Arrow, Bomb, Throw, objDispatchPutWork, Entity_RunAction, Boots,
    objDispatchAction, objDispatchPutWork, boots_nop, (EntityFunc)Callback_Empty0, (EntityFunc)Callback_Empty1,
    (EntityFunc)Callback_Empty2, (EntityFunc)Callback_Empty3, actorDispatch, Beam,
};

// Generic object dispatch, 0x02076b24. Runs the entry of objDispatchTable for the object's id, then clears the contact
// flag bit 0x80 that the update has just used.
void objDispatchClearContact(Entity *e) {
    objDispatchTable[e->objId](e);
    e->contactFlags = e->contactFlags & 0x7f;
}

// Removes the object (PutObjWork).
void objDispatchPutWork(Entity *e) {
    PutObjWork(e);
}
