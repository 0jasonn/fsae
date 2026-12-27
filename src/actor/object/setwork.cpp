#include "engine/functions.h"
#include "global.h"
#include "engine/objwork.h"

// Creation of set actors: single ones, lists from a table, and the common effects.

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

// Creates and registers a set actor of the given id and types; NULL when no object is free.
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

// Like GetSetWork, with an object of the special pool.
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

// Creates a smoke effect (kemuri) at the actor.
void KemuriSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 2, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

// Creates the other smoke effect (type 0x11) at the actor.
void SKemuriSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 0x11, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

// Creates a burst effect (hajike) at the actor.
void HajikeSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 6, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

// Creates a water splash effect (mizupocha) at the actor.
void MizupochaSet(Entity *e) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 0xb, 0);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopy(e, spawn);
}

// Creates a surprise mark (bikkuri) at the offset (a, b) in pixels from the actor.
void BikkuriSet(Entity *e, s32 a, s32 b) {
    Entity *spawn;

    spawn = GetSetWork(0xf, 0x18, 0x20);
    if (spawn == NULL) {
        return;
    }
    ObjPosCopyOfs32(e, spawn, (s16)a << 16, (s16)b << 16);
}

// Creates an item (set actor 0) of type id at the actor's position and returns it.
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
