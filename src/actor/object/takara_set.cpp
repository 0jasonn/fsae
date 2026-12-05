#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "actor/object/setspawn.h"
#include "actor/object/setwork.h"

extern const u8 data_02117a88[][4]; // chest record table: set kind, set id, set type, value written to +0x7e
extern const u8 data_02117abc[4];   // record of kind 0x11 (first choice)
extern const u8 data_02117aa0[4];   // record of kind 0x11 (second choice)
extern u32 data_0212c54c;           // the one existing kind 0x0f chest (0 when none)
void haneSet(Entity *e);

// set_takara2 (0x0207bde0): places the chest of the given kind at the cell encoded in value (row in bits 6-11, column
// in bits 0-5). Kind 0x0e is a hane-set object, 0x0f the single special chest, 0x11 picks one of two records at random;
// every other kind spawns the set work of its record.
void set_takara2(u8 kind, u16 value, Entity *e) {
    const u8 *record = data_02117a88[kind];
    Entity *obj;
    u32 roll;

    switch (kind) {
    case 0xe:
        obj = GetObjWork();
        if (obj == NULL) {
            return;
        }
        obj->objKind = 8;
        obj->objId = 4;
        obj->type = 0xfe;
        obj->x.HALF.HI = ((value & 0x3f) << 4) | 8;
        obj->y.HALF.HI = ((value & 0xfc0) >> 2) | 8;
        RegistObjWork(2, obj);
        func_0208ae30(obj);
        if ((e->layer & 0x4000) && (obj->layer & 0x8000)) {
            if (GetCellKind(((e->x.HALF.HI >> 4) | ((e->y.HALF.HI >> 4) << 6)), 0x8000) != 0) {
                obj->layer = obj->layer & 0x7fff;
                obj->layer = obj->layer | 0x4000;
            }
        }
        haneSet(obj);
        return;
    case 0xf:
        if (data_0212c54c != 0) {
            return;
        }
        obj = GetObjWork();
        if (obj == NULL) {
            return;
        }
        obj->objKind = 6;
        obj->objId = 0x3d;
        obj->x.HALF.HI = ((value & 0x3f) << 4) | 8;
        obj->y.HALF.HI = ((value & 0xfc0) >> 2) | 8;
        RegistObjWork(2, obj);
        data_0212c54c = (u32)obj;
        return;
    case 0x11:
        roll = Random();
        record = data_02117abc;
        if (Set_Kind11Threshold[gameState.unk_01] < (roll & 0x1f)) {
            record = data_02117aa0;
        }
        break;
    }
    obj = GetSetWork(record[0], record[1], record[2]);
    if (obj == NULL) {
        return;
    }
    obj->contactedEntity = e;
    obj->x.HALF.HI = ((value & 0x3f) << 4) | 8;
    obj->y.HALF.HI = ((value & 0xfc0) >> 2) | 8;
    *(u16 *)((u8 *)obj + 0x7e) = record[3];
    if (record[0] == 0xb) {
        playerWork[e->type].state = 8;
        playerWork[e->type].stateTimer = 0;
    }
    func_0208ae30(obj);
}
