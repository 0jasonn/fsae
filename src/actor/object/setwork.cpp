#include "engine/functions.h"
#include "global.h"
#include "engine/objwork.h"

// setwork.cpp: 0x02076804 .. 0x02076a20, 9 functions. Address -> name:
//   0x02076804 SetTblSetWorks, 0x02076858 GetSetWork, 0x02076898 GetSetWorkSp, 0x020768d8 KemuriSet,
//   0x02076904 SKemuriSet, 0x02076930 HajikeSet, 0x0207695c MizupochaSet, 0x02076988 BikkuriSet, 0x020769d4 ItemSet

// SetTblSetWorks (0x02076804): walks a table of 5-byte entries {kind, a, b, x, y} ended by kind == 0, fetches the
// set work of each entry with GetSetWork and places it at (x, y). Returns FALSE as soon as one is missing.
BOOL SetTblSetWorks(const u8 *table) {
    const u8 *entry = table;
    while (entry[0] != 0) {
        Entity *work = GetSetWork(entry[0], entry[1], entry[2]);
        if (work == NULL) return FALSE;
        work->x.HALF.HI = entry[3];
        work->y.HALF.HI = entry[4];
        entry += 5;
    }
    return TRUE;
}

// Set work helpers (module setwork). Address -> name:
//   0x02076858 GetSetWork (original name)
//   0x02076898 GetSetWorkSp (original name)
//   0x020768d8 KemuriSet (original name)
//   0x02076904 SKemuriSet (original name)
//   0x02076930 HajikeSet (original name)
//   0x0207695c MizupochaSet (original name)
//   0x02076988 BikkuriSet (original name)
//   0x020769d4 ItemSet (original name)

Entity *GetSetWork(s32 kind, s32 type, s32 type2) {
    Entity *e;

    e = GetObjWork();
    if (e != NULL) {
        e->objKind = 6;
        e->objId = kind;
        e->type = type;
        e->type2 = type2;
        RegistObjWork(6, e);
    }
    return e;
}

Entity *GetSetWorkSp(u8 kind, u8 type, u8 type2) {
    Entity *e;

    e = GetObjWorkSp();
    if (e != NULL) {
        e->objKind = 6;
        e->objId = kind;
        e->type = type;
        e->type2 = type2;
        RegistObjWork(6, e);
    }
    return e;
}

void KemuriSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 2, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

void SKemuriSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 0x11, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

void HajikeSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 6, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

void MizupochaSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 0xb, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

void BikkuriSet(Entity *e, s32 a, s32 b) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 0x18, 0x20);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, spawn, (s16)a << 16, (s16)b << 16);
}

Entity *ItemSet(Entity *e, u8 id) {
    Entity *spawn;

    spawn = GetSetWork(0, 0, 0);
    if (spawn != NULL) {
        spawn->x.WORD = e->x.WORD;
        spawn->y.WORD = e->y.WORD;
        spawn->type = id;
        spawn->layer = e->layer;
        UpdateSpriteForCollisionLayer(spawn);
    }
    return spawn;
}
