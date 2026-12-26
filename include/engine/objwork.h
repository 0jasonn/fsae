#ifndef ENGINE_OBJWORK_H
#define ENGINE_OBJWORK_H

#include "engine/entity.h"

// Entity pool helpers (0x0204bbb8..0x0204c250). Declared here until the reviewer moves them into engine/functions.h.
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

extern u8 putWorkSlots[];  // free pool slot stack
extern u8 putWorkCount;    // free pool slot count
extern u8 objWorkPool[];   // object pool
extern u8 objWorkSpPool[]; // end of the enemy part of the pool
extern u8 objWorkCount;    // spawn limit, children are not spawned while it is 0x70 or more
extern u8 objWorkSpCount;

extern u16 playerPushCells[]; // cell of the block each player is pushing (0xffff none)

#endif
