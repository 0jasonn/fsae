#include "engine/functions.h"
#include "global.h"
#include "actor/object/tama11.h"
#include "engine/player.h"
#include "engine/vgroup.h"
#include "engine/vgroup_slots.h"
#include "engine/obj_list.h"

// Module vgroup: VGroupInit, VGroupManager, GetVGroup, PutVGroup, VGroupLoadWait, GetVgRemain, setVGroup,
// createVGroup, countVGroupLine, actorDispatch.

BOOL MdmaCheck(void);

// Clears the VRAM group slots and the request queue and reserves slots 0 to 7 and 0x2b to 0x3f.
void VGroupInit(void) {
    u8 i;

    MemClearFast(vgroupSlots, 0x100);
    MemClearFast(vgroupQueue, 0x100);
    for (i = 0; i < 8; i++) {
        vgroupSlots[i].state = 0xff;
        vgroupSlots[i].link = 0xff;
    }
    for (i = 0x2b; i < 0x40; i++) {
        vgroupSlots[i].state = 0xff;
        vgroupSlots[i].link = 0xff;
    }
}

// Takes the first queued request whose slot is ready (MdmaCheck), loads its graphics from the Zelda resource into VRAM,
// then either frees its slot or, when bit 31 of its header is set, requeues the rest of the request.
void VGroupManager(void) {
    u8 slot;
    s32 size;
    u16 id;
    u32 *request;
    void *graphics;

    for (slot = 8; slot < 0x2b; slot++) {
        if (vgroupQueue[slot] == 0) {
            continue;
        }
        if (!MdmaCheck()) {
            continue;
        }
        request = (u32 *)vgroupQueue[slot];
        id = (s16)(request[0] & 0xffffff);
        size = 0;
        if (gameState.themeNo >= 6) {
            switch (id - 0xd9) {
            case 0:
            case 7:
            case 14:
            case 20:
                id = 0x114;
                break;
            case 1:
            case 8:
            case 15:
            case 21:
                id = 0x115;
                break;
            case 2:
            case 9:
            case 16:
            case 22:
                id = 0x116;
                break;
            }
        } else {
            id = GetResTranslateID(id, vgroupIdTable, 0x3b);
        }
        graphics = KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &size, id);
        QueueDma((slot << 9) + 0x6400000, graphics, (u16)size);
        vgroupQueue[slot] = 0;
        if (!(request[0] & 0x80000000)) {
            vgroupSlots[vgroupSlots[slot].state & 0x3f].state &= 0xbf;
        } else {
            vgroupQueue[(u8)(slot + (u8)((request[1] + 0x1ff) >> 9))] = (u32)((u8 *)request + 8);
        }
        return;
    }
}

// GetVGroup (0x02081088): attaches the object to the slot already holding the id, or reserves a run of free line slots
// for it. Returns 0 on success and 0xff when no run of free slots fits.
u8 GetVGroup(Entity *e, u16 id) {
    VGROUP_ *slot;
    VGROUP_ *line;
    u8 count;
    u8 start;

    slot = vgroupSlots;
    do {
        if ((*(u16 *)&slot->id & 0xff) == id) {
            setVGroup(e, slot);
            return 0;
        }
        slot++;
    } while (slot < (VGROUP_ *)vgroupSlotsEnd);
    count = countVGroupLine(id);
    line = vgroupLines;
    do {
        if (line->link == 0) {
            for (start = 0; start < count; start++) {
                if (line[start].link != 0) {
                    break;
                }
            }
            if (start == count) {
                createVGroup(line, id, count);
                setVGroup(e, line);
                return 0;
            }
        }
        line++;
    } while (line < (VGROUP_ *)vgroupSlotsEnd);
    return 0xff;
}

extern const EntityFunc actorStateTable[];

// Releases e's VRAM group: takes one use off each of its slots.
void PutVGroup(Entity *e) {
    VGROUP_ *slot;
    u8 id;

    id = e->vgroupIndex;
    if (id == 0) {
        return;
    }
    slot = &vgroupSlots[id];
    if ((slot->state & 0x3f) != id) {
        return;
    }
    do {
        if (slot->link != 0) {
            slot->link--;
        }
        slot++;
    } while ((slot->state & 0x3f) == id);
}

// Returns the load-wait bit (0x40) of the state of e's group.
u32 VGroupLoadWait(Entity *e) {
    return vgroupSlots[e->vgroupIndex].state & 0x40;
}

// Returns the length of the longest run of free slots.
u32 GetVgRemain(void) {
    VGROUP_ *line;
    u32 best;
    u8 run;

    best = 0;
    line = vgroupLines;
    do {
        if (line->link == 0) {
            run = 0;
            do {
                line++;
                run++;
            } while (line->link == 0);
            if (best < run) {
                best = run;
            }
        }
        line++;
    } while (line < (VGROUP_ *)vgroupSlotsEnd);
    return best;
}

// setVGroup (0x0208121c): attaches a group to an object (sprite settings and the group index) and adds one link to each
// of its slots.
void setVGroup(Entity *e, VGROUP_ *group) {
    s32 count;
    u32 kind;

    kind = (group->state & 0x3f) << 4;
    e->tileLo = kind;
    e->spriteSettings.tileHi = kind >> 8;
    e->vgroupIndex = group->state & 0x3f;
    count = (*(u16 *)&group->id & 0xff00) >> 8;
    while (count-- > 0) {
        group->link++;
        group++;
    }
}

// createVGroup (0x02081288): makes a group of count slots from first, and queues the request of the group id.
void createVGroup(VGROUP_ *first, u16 id, u8 count) {
    u8 index;
    u8 i;
    volatile u32 dispcnt;

    index = ((u32)first - (u32)vgroupSlots) >> 2;
    for (i = 0; i < count; i++) {
        first[i].state = index | 0x80;
        first[i].link = 0;
        *(u16 *)&first[i].id = 0;
    }
    *(u16 *)&first->id = ((count << 8) & 0xff00) | (id & 0xff);
    dispcnt = *(volatile u32 *)0x04000000;
    dispcnt;
    vgroupQueue[index] = vgroupRequestTable[id];
}

// Returns how many VRAM lines (0x200 bytes each) the request list of group id needs.
u8 countVGroupLine(u16 id) {
    u32 *record;
    u8 total;

    total = 0;
    record = (u32 *)vgroupRequestTable[id] - 2;
    do {
        record += 2;
        total += (record[1] + 0x1ff) >> 9;
    } while (record[0] & 0x80000000);
    return total;
}

// actorDispatch (0x02081360): an action handler from actorStateTable, then DrawEntity. Same shape as Throw.
void actorDispatch(Entity *e) {
    if (objActionsFrozen == 0) {
        actorStateTable[e->action](e);
    }
    DrawEntity(e);
}
