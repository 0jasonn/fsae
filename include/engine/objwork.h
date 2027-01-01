#ifndef ENGINE_OBJWORK_H
#define ENGINE_OBJWORK_H

#include "engine/entity.h"

// Entity pool helpers (0x0204bbb8..0x0204c250).
extern "C" {
void ObjMove(void);
Entity *GetObjWorkSp(void);
void DeletePutWork(void);
Entity *SearchWork(s32 id, s32 list);
Entity *SearchWorkNext(Entity *start, s32 list);
}
void ObjMoveInit(void);
void ObjWorkPoolClear(void);
Entity *GetObjWork2(Entity *e);
Entity *GetChildWork(Entity *parent, u8 type, u8 type2);
void RotateObjWork(u8 list);

// The functions of the object kinds (objKindMoveFuncs)
extern "C" {
void EnemyMain(Entity *e); // gba/gba_enemy.s
void TamaMain(Entity *e);  // gba/gba_misc.s
}
void Entity_DispatchByUnk09(Entity *e);  // game/pause_exit.cpp
void objDispatchClearContact(Entity *e); // actor/object/objdispatch.cpp
void SetMove(Entity *e);                 // actor/object/setmove.cpp

extern u8 putWorkSlots[];  // free pool slot stack
extern u8 putWorkCount;    // free pool slot count
extern u8 objWorkPool[];   // object pool
extern u8 objWorkSpPool[]; // end of the enemy part of the pool
extern u8 objWorkCount;    // spawn limit, children are not spawned while it is 0x70 or more
extern u8 objWorkSpCount;

extern u16 playerPushCells[]; // cell of the block each player is pushing (0xffff none)

extern const u8 defaultHitbox[]; // engine/default_hitbox.cpp
extern const u8 plHitbox[];      // engine/default_hitbox.cpp

#endif
