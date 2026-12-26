#include "engine/functions.h"
#include "engine/misc.h"
#include "engine/objwork.h"
#include "global.h"
#include "types.h"
#include "actor/object/putobj.h"

// Module objwork: ObjWorkPoolClear, ObjMoveInit, ObjMove, GetObjWork, GetObjWork2, GetObjWorkSp, GetEnemyWork,
// GetTamaWork, GetTamaWork2, GetChildWork, PutObjWork, DeletePutWork, RegistObjWork, RotateObjWork, SearchWork,
// SearchWorkNext.

// Data used by the entity pool and its lists (declared here, not in a shared header yet)
extern u8 data_0212f890[];
extern u8 data_02134290[];
extern u8 data_02134890[];
extern u8 data_021348d4;
extern u8 data_0212c4f4;
extern u8 data_0212c4cc;
extern const u8 data_020d7c60[];
extern const u8 data_020d7dc8[];
extern u8 data_02134dd0[];
extern u16 data_0213493c[];
extern EntityFunc data_02103c50[];
void func_02084460(void);

// Entities are 0x80 bytes apart in the pool
#define ENTITY_POOL_STRIDE 0x80

// Clears the whole entity pool (0x5000 bytes)
void ObjWorkPoolClear(void) {
    OSi_CpuClear32(0, data_0212f890, 0x5000);
}

// Resets every list head to point at itself and clears the three list counters
void ObjMoveInit(void) {
    EntityNode *end;
    EntityNode *node;

    node = objListHeads;
    end = objListHeads + 8;
    if (node < end) {
        do {
            node->next = node;
            node->prev = node;
            node++;
        } while (node < end);
    }
    data_0212c4f4 = 0;
    data_021348d4 = 0;
    data_0212c4cc = 0;
}

// Runs the per-kind update function of every entity in every list. data_0212c52c follows the walk so that an entity
// removed by its own update does not break the loop.
void ObjMove(void) {
    EntityNode *node;
    EntityNode *end;
    EntityNode *list;

    data_0213493c[0] = data_0213493c[1] = data_0213493c[2] = data_0213493c[3] = 0xffff;
    list = objListHeads;
    end = objListHeads + 8;
    while (list < end) {
        node = list->next;
        data_0212c52c = node;
        if (node != list) {
            do {
                data_02103c50[((Entity *)node)->objKind]((Entity *)node);
                if (node == data_0212c52c) {
                    func_02084460();
                }
                node = data_0212c52c->next;
                data_0212c52c = node;
            } while (node != list);
        }
        if (list == &objListHeads[1]) {
            AfterPlayer();
        }
        list++;
    }
    DeletePutWork();
}

// First free entity in the main pool (its link word is 0), or NULL
Entity *GetObjWork(void) {
    u8 *p;
    u8 *end;

    p = data_0212f890;
    end = data_02134290;
    if (p < end) {
        do {
            if (*(u32 *)p == 0) {
                return (Entity *)p;
            }
            p += ENTITY_POOL_STRIDE;
        } while (p < end);
    }
    return 0;
}

// Next free entity after start, searching up to data_02134890
Entity *GetObjWork2(Entity *start) {
    u8 *p;
    u8 *end;

    p = (u8 *)start + ENTITY_POOL_STRIDE;
    if (p >= data_02134290) {
        return 0;
    }
    end = data_02134890;
    if (p < end) {
        do {
            if (*(u32 *)p == 0) {
                return (Entity *)p;
            }
            p += ENTITY_POOL_STRIDE;
        } while (p < end);
    }
    return 0;
}

// First free entity of the special pool (data_02134290..data_02134890)
Entity *GetObjWorkSp(void) {
    u8 *p;
    u8 *end;

    p = data_02134290;
    end = data_02134890;
    if (p < end) {
        do {
            if (*(u32 *)p == 0) {
                return (Entity *)p;
            }
            p += ENTITY_POOL_STRIDE;
        } while (p < end);
    }
    return 0;
}

// Takes a free entity for an enemy with the given id and registers it in list 4
Entity *GetEnemyWork(u16 id) {
    Entity *e;

    e = GetObjWork();
    if (e == 0) {
        return 0;
    }
    e->objKind = 3;
    e->objId = (u8)id;
    RegistObjWork(4, e);
    return e;
}

// Takes a free entity for a shot with the given id and registers it in list 5
Entity *GetTamaWork(u16 id) {
    Entity *e;

    e = GetObjWork();
    if (e == 0) {
        return 0;
    }
    e->objKind = 4;
    e->objId = (u8)id;
    RegistObjWork(5, e);
    return e;
}

// Takes a free entity for a shot with the given id and registers it in list 3
Entity *GetTamaWork2(u16 id) {
    Entity *e;

    e = GetObjWork();
    if (e == 0) {
        return 0;
    }
    e->objKind = 4;
    e->objId = (u8)id;
    RegistObjWork(3, e);
    return e;
}

// Allocates a child of parent (same kind and list), copies its type and position data and registers it
Entity *GetChildWork(Entity *parent, u8 type, u8 type2) {
    Entity *child;
    u8 kind;

    child = GetObjWork();
    if (child != 0) {
        kind = parent->objKind;
        child->objKind = kind;
        child->objId = parent->objId;
        child->type = type;
        child->type2 = type2;
        child->layer = parent->layer;
        child->areaIndex = parent->areaIndex;
        RegistObjWork(data_020d7c60[kind], child);
    }
    return child;
}

// PutObjWork(e) (0x0204be88): releases an object. The object's group and owner bookkeeping is undone, the color
// slot of its init table row is released (PutObjColor, unless the row has bit 15 set), the object leaves the active
// list, its fields are cleared and its pool slot goes back on the free stack.
void PutObjWork(Entity *e) {
    PutObjOwner *owner;
    const u16 *row;
    const u16 *sub;
    u16 value;

    if (((EntityNode *)e)->next == NULL) {
        return;
    }
    if (e->vgroupIndex != 0) {
        PutVGroup(e);
    }
    switch (e->objKind) {
    case 3:
        owner = (PutObjOwner *)e->linkedEntity;
        if (owner != NULL) {
            owner->childCount -= 1;
            if (e->spawnSlot != 0) {
                owner = (PutObjOwner *)e->linkedEntity;
                owner->childFlags &= (u16)~flagBits[(e->spawnSlot - 1) & 0x1f];
            }
        }
        row = enemyInitTable + e->objId * 8;
        if (row[0] == 0xffff) {
            sub = enemyInitIndirect[row[1]];
            value = ((const u16 *)((const u8 *)sub + e->type * 0x10))[1];
            if (!(value & 0x8000)) {
                PutObjColor(value);
            }
        } else {
            if (!(row[1] & 0x8000)) {
                PutObjColor(row[1]);
            }
        }
        break;
    case 6:
        row = setInitTable + e->objId * 3;
        if (row[0] == 0xffff) {
            sub = setInitSubTables[row[1]];
            sub = sub + e->type * 3;
            value = sub[1];
            if (!(value & 0x8000)) {
                PutObjColor(value);
            }
        } else {
            if (row[0] == 0xfffe) {
                break;
            }
            if (!(row[1] & 0x8000)) {
                PutObjColor(row[1]);
            }
        }
        break;
    case 4:
        row = tamaInitTable + e->objId * 8;
        if (row[0] == 0xffff) {
            sub = tamaInitSubTables[row[1]];
            value = ((const u16 *)((const u8 *)sub + e->type * 0x10))[1];
            if (!(value & 0x8000)) {
                PutObjColor(value);
            }
        } else {
            if (!(row[1] & 0x8000)) {
                PutObjColor(row[1]);
            }
        }
        break;
    }
    ((EntityNode *)e)->prev->next = ((EntityNode *)e)->next;
    ((EntityNode *)e)->next->prev = ((EntityNode *)e)->prev;
    if (e == (Entity *)data_0212c52c) {
        data_0212c52c = ((EntityNode *)e)->prev;
    }
    e->spriteSettings.draw = 0;
    e->statusFlags = 0;
    e->contactFlags = 0;
    e->knockbackDuration = 0;
    e->health = 0;
    ((EntityNode *)e)->next = NULL;
    data_02134dd0[data_021348d4++] = (u32)((u8 *)e - data_0212f890) >> 7;
    if ((u8 *)e < data_02134290) {
        data_0212c4f4 -= 1;
    } else {
        data_0212c4cc -= 1;
    }
}

// Data used by the entity pool and its lists (declared here, not in a shared header yet)

// Entities are 0x80 bytes apart in the pool
#define ENTITY_POOL_STRIDE 0x80

// Frees every entity whose index is listed in data_02134dd0 (count in data_021348d4)
void DeletePutWork(void) {
    u8 *table;
    u8 count;

    table = data_02134dd0;
    count = data_021348d4;
    data_021348d4 = count - 1;
    if (count != 0) {
        do {
            OSi_CpuClear32(0, data_0212f890 + (*table << 7), 0x80);
            table++;
            count = data_021348d4;
            data_021348d4 = count - 1;
        } while (count != 0);
    }
    data_021348d4 = 0;
}

// Appends e to the end of a list and counts it in the matching counter
void RegistObjWork(int list, Entity *e) {
    EntityNode *head;

    head = &objListHeads[list];
    ((EntityNode *)e)->next = head;
    ((EntityNode *)e)->prev = head->prev;
    head->prev->next = (EntityNode *)e;
    head->prev = (EntityNode *)e;
    if (e->hitbox == 0) {
        e->hitbox = data_020d7dc8;
    }
    e->drawFlags.sortPriority = 2;
    if ((u8 *)e < data_02134290) {
        data_0212c4f4++;
    } else {
        data_0212c4cc++;
    }
}

// Moves the first entity of a list to its end (no-op for lists with at most one entry)
void RotateObjWork(u8 list) {
    EntityNode *head;
    EntityNode *node;

    head = &objListHeads[list];
    node = head->next;
    if (node == head->prev) {
        return;
    }
    node->prev->next = node->next;
    node->next->prev = node->prev;
    if ((u8 *)node < data_02134290) {
        data_0212c4f4--;
    } else {
        data_0212c4cc--;
    }
    RegistObjWork(list, (Entity *)node);
}

// First entity of list with the given id, or NULL
Entity *SearchWork(s32 id, s32 list) {
    EntityNode *head;
    EntityNode *node;

    head = &objListHeads[list];
    node = head->next;
    while (node != head) {
        if (((Entity *)node)->objId == id) {
            return (Entity *)node;
        }
        node = node->next;
    }
    return 0;
}

// Next entity after start in list with the same id as start, or NULL
Entity *SearchWorkNext(Entity *start, s32 list) {
    EntityNode *head;
    EntityNode *node;
    u8 id;

    head = &objListHeads[list];
    node = ((EntityNode *)start)->next;
    if (node != head) {
        id = start->objId;
        do {
            if (((Entity *)node)->objId == id) {
                return (Entity *)node;
            }
            node = node->next;
        } while (node != head);
    }
    return 0;
}
