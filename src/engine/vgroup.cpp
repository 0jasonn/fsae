#include "engine/functions.h"
#include "global.h"
#include "actor/object/tama11.h"
#include "engine/player.h"
#include "engine/vgroup.h"
#include "engine/vgroup_slots.h"
#include "engine/obj_list.h"

// Module vgroup: VGroupInit, VGroupManager, GetVGroup, PutVGroup, VGroupLoadWait, GetVgRemain, setVGroup,
// createVGroup, countVGroupLine.

BOOL MdmaCheck(void);

// The request list of every group id: resource id (bit 31: one more entry follows) and size, which Knife_objvram_init
// fills in from the resource when it is 0. The number in a name is the group id; the order of the lists is the one the
// ROM layout needs.
static const VGroupRequest vgroupRequest1[] = {{0x117}};
static const VGroupRequest vgroupRequest2[] = {{0x118}};
static const VGroupRequest vgroupRequest4[] = {{0x119}};
static const VGroupRequest vgroupRequest5[] = {{0x11a}};
static const VGroupRequest vgroupRequest6[] = {{0x11b}};
static const VGroupRequest vgroupRequest10[] = {{0x99}};
static const VGroupRequest vgroupRequest11[] = {{0xa2}};
static const VGroupRequest vgroupRequest12[] = {{0x11c}};
static const VGroupRequest vgroupRequest13[] = {{0x11d}};
static const VGroupRequest vgroupRequest14[] = {{0xbd}};
static const VGroupRequest vgroupRequest15[] = {{0xd6}};
static const VGroupRequest vgroupRequest16[] = {{0xcd}};
static const VGroupRequest vgroupRequest17[] = {{0xbe}};
static const VGroupRequest vgroupRequest18[] = {{0xbf}};
static const VGroupRequest vgroupRequest19[] = {{0xc0}};
static const VGroupRequest vgroupRequest20[] = {{0x13b}};
static const VGroupRequest vgroupRequest22[] = {{0x11e}};
static const VGroupRequest vgroupRequest23[] = {{0x11f}};
static const VGroupRequest vgroupRequest24[] = {{0x120}};
static const VGroupRequest vgroupRequest25[] = {{0xd7}};
static const VGroupRequest vgroupRequest26[] = {{0x121}};
static const VGroupRequest vgroupRequest27[] = {{0x122}};
static const VGroupRequest vgroupRequest28[] = {{0x9b}};
static const VGroupRequest vgroupRequest30[] = {{0x19a}};
static const VGroupRequest vgroupRequest31[] = {{0xd8}};
static const VGroupRequest vgroupRequest32[] = {{0x13c}};
static const VGroupRequest vgroupRequest33[] = {{0x123}};
static const VGroupRequest vgroupRequest34[] = {{0xe2}};
static const VGroupRequest vgroupRequest35[] = {{0xe1}};
static const VGroupRequest vgroupRequest36[] = {{0xe0}};
static const VGroupRequest vgroupRequest38[] = {{0x124}};
static const VGroupRequest vgroupRequest42[] = {{0xdf}};
static const VGroupRequest vgroupRequest43[] = {{0xde}};
static const VGroupRequest vgroupRequest44[] = {{0x125}};
static const VGroupRequest vgroupRequest45[] = {{0xc9}};
static const VGroupRequest vgroupRequest46[] = {{0xca}};
static const VGroupRequest vgroupRequest47[] = {{0xcb}};
static const VGroupRequest vgroupRequest48[] = {{0xe3}};
static const VGroupRequest vgroupRequest49[] = {{0xd1}};
static const VGroupRequest vgroupRequest50[] = {{0xc1}};
static const VGroupRequest vgroupRequest52[] = {{0xc2}};
static const VGroupRequest vgroupRequest53[] = {{0x126}};
static const VGroupRequest vgroupRequest54[] = {{0x127}};
static const VGroupRequest vgroupRequest37[] = {{0x128}};
static const VGroupRequest vgroupRequest55[] = {{0x13d}};
static const VGroupRequest vgroupRequest39[] = {{0x13e}};
static const VGroupRequest vgroupRequest40[] = {{0x13f}};
static const VGroupRequest vgroupRequest56[] = {{0xc3}};
static const VGroupRequest vgroupRequest57[] = {{0x129}};
static const VGroupRequest vgroupRequest58[] = {{0xe9}};
static const VGroupRequest vgroupRequest59[] = {{0xe8}};
static const VGroupRequest vgroupRequest60[] = {{0xe7}};
static const VGroupRequest vgroupRequest67[] = {{0xe5}};
static const VGroupRequest vgroupRequest68[] = {{0xe6}};
static const VGroupRequest vgroupRequest69[] = {{0x12a}};
static const VGroupRequest vgroupRequest70[] = {{0x12b}};
static const VGroupRequest vgroupRequest71[] = {{0x12c}};
static const VGroupRequest vgroupRequest72[] = {{0x141}};
static const VGroupRequest vgroupRequest73[] = {{0xd2}};
static const VGroupRequest vgroupRequest74[] = {{0xc4}};
static const VGroupRequest vgroupRequest75[] = {{0x1b1}};
static const VGroupRequest vgroupRequest76[] = {{0xc5}};
static const VGroupRequest vgroupRequest77[] = {{0x12d}};
static const VGroupRequest vgroupRequest78[] = {{0x12e}};
static const VGroupRequest vgroupRequest79[] = {{0xa5, 0x800}};
static const VGroupRequest vgroupRequest80[] = {{0x12f}};
static const VGroupRequest vgroupRequest81[] = {{0xea}};
static const VGroupRequest vgroupRequest82[] = {{0x130}};
static const VGroupRequest vgroupRequest83[] = {{0x131}};
static const VGroupRequest vgroupRequest84[] = {{0xdc}};
static const VGroupRequest vgroupRequest85[] = {{0xdb}};
static const VGroupRequest vgroupRequest86[] = {{0xda}};
static const VGroupRequest vgroupRequest87[] = {{0xd9}};
static const VGroupRequest vgroupRequest88[] = {{0xdd}};
static const VGroupRequest vgroupRequest89[] = {{0xec}};
static const VGroupRequest vgroupRequest90[] = {{0xc8}};
static const VGroupRequest vgroupRequest94[] = {{0xcc}};
static const VGroupRequest vgroupRequest95[] = {{0xe4}};
static const VGroupRequest vgroupRequest96[] = {{0xc6}};
static const VGroupRequest vgroupRequest97[] = {{0x132}};
static const VGroupRequest vgroupRequest98[] = {{0x140}};
static const VGroupRequest vgroupRequest99[] = {{0x133}};
static const VGroupRequest vgroupRequest100[] = {{0xc7}};
static const VGroupRequest vgroupRequest101[] = {{0xa6}};
static const VGroupRequest vgroupRequest102[] = {{0x134}};
static const VGroupRequest vgroupRequest103[] = {{0xed}};
static const VGroupRequest vgroupRequest104[] = {{0xee}};
static const VGroupRequest vgroupRequest105[] = {{0xef}};
static const VGroupRequest vgroupRequest64[] = {{0xce}};
static const VGroupRequest vgroupRequest65[] = {{0xcf}};
static const VGroupRequest vgroupRequest66[] = {{0xd0}};
static const VGroupRequest vgroupRequest109[] = {{0x135}};
static const VGroupRequest vgroupRequest110[] = {{0x136}};
static const VGroupRequest vgroupRequest111[] = {{0x137}};
static const VGroupRequest vgroupRequest112[] = {{0x138}};
static const VGroupRequest vgroupRequest113[] = {{0x100a}};
static const VGroupRequest vgroupRequest144[] = {{0x100a}};
static const VGroupRequest vgroupRequest145[] = {{0x100a}};
static const VGroupRequest vgroupRequest114[] = {{0xbc}};
static const VGroupRequest vgroupRequest115[] = {{0x139}};
static const VGroupRequest vgroupRequest116[] = {{0x96}};
static const VGroupRequest vgroupRequest117[] = {{0x13a}};
static const VGroupRequest vgroupRequest91[] = {{0xf0}};
static const VGroupRequest vgroupRequest122[] = {{0xb2}};
static const VGroupRequest vgroupRequest123[] = {{0xb3}};
static const VGroupRequest vgroupRequest63[] = {{0xd3}};
static const VGroupRequest vgroupRequest62[] = {{0xd4}};
static const VGroupRequest vgroupRequest61[] = {{0xd5}};
static const VGroupRequest vgroupRequest124[] = {{0xb1}};
static const VGroupRequest vgroupRequest125[] = {{0x19b}};
static const VGroupRequest vgroupRequest126[] = {{0x19c}};
static const VGroupRequest vgroupRequest127[] = {{0x19d}};
static const VGroupRequest vgroupRequest128[] = {{0x199}};
static const VGroupRequest vgroupRequest130[] = {{0x19e}};
static const VGroupRequest vgroupRequest7[] = {{0x1a1}};
static const VGroupRequest vgroupRequest8[] = {{0x19f}};
static const VGroupRequest vgroupRequest9[] = {{0x1a0}};
static const VGroupRequest vgroupRequest131[] = {{0x1a2}};
static const VGroupRequest vgroupRequest132[] = {{0x800001a4}, {0x800001a5}, {0x1a6}};
static const VGroupRequest vgroupRequest133[] = {{0x1a9}};
static const VGroupRequest vgroupRequest134[] = {{0x1aa}};
static const VGroupRequest vgroupRequest135[] = {{0x1ab}};
static const VGroupRequest vgroupRequest136[] = {{0x1ac}};
static const VGroupRequest vgroupRequest137[] = {{0xeb}};
static const VGroupRequest vgroupRequest138[] = {{0x1ad}};
static const VGroupRequest vgroupRequest139[] = {{0x1b0}};
static const VGroupRequest vgroupRequest140[] = {{0x1ae}};
static const VGroupRequest vgroupRequest141[] = {{0x1af}};
static const VGroupRequest vgroupRequest142[] = {{0x1b2}};
static const VGroupRequest vgroupRequest143[] = {{0x1a3}};
static const VGroupRequest vgroupRequest3[] = {{0xa1}};
static const VGroupRequest vgroupRequest21[] = {{0x1e8}};
static const VGroupRequest vgroupRequest0[] = {{0}};

const VGroupRequest *vgroupRequestTable[] = {
    vgroupRequest0, vgroupRequest1, vgroupRequest2, vgroupRequest3, vgroupRequest4, vgroupRequest5, vgroupRequest6,
    vgroupRequest7, vgroupRequest8, vgroupRequest9, vgroupRequest10, vgroupRequest11, vgroupRequest12,
    vgroupRequest13, vgroupRequest14, vgroupRequest15, vgroupRequest16, vgroupRequest17, vgroupRequest18,
    vgroupRequest19, vgroupRequest20, vgroupRequest21, vgroupRequest22, vgroupRequest23, vgroupRequest24,
    vgroupRequest25, vgroupRequest26, vgroupRequest27, vgroupRequest28, NULL, vgroupRequest30, vgroupRequest31,
    vgroupRequest32, vgroupRequest33, vgroupRequest34, vgroupRequest35, vgroupRequest36, vgroupRequest37,
    vgroupRequest38, vgroupRequest39, vgroupRequest40, NULL, vgroupRequest42, vgroupRequest43, vgroupRequest44,
    vgroupRequest45, vgroupRequest46, vgroupRequest47, vgroupRequest48, vgroupRequest49, vgroupRequest50, NULL,
    vgroupRequest52, vgroupRequest53, vgroupRequest54, vgroupRequest55, vgroupRequest56, vgroupRequest57,
    vgroupRequest58, vgroupRequest59, vgroupRequest60, vgroupRequest61, vgroupRequest62, vgroupRequest63,
    vgroupRequest64, vgroupRequest65, vgroupRequest66, vgroupRequest67, vgroupRequest68, vgroupRequest69,
    vgroupRequest70, vgroupRequest71, vgroupRequest72, vgroupRequest73, vgroupRequest74, vgroupRequest75,
    vgroupRequest76, vgroupRequest77, vgroupRequest78, vgroupRequest79, vgroupRequest80, vgroupRequest81,
    vgroupRequest82, vgroupRequest83, vgroupRequest84, vgroupRequest85, vgroupRequest86, vgroupRequest87,
    vgroupRequest88, vgroupRequest89, vgroupRequest90, vgroupRequest91, NULL, NULL, vgroupRequest94, vgroupRequest95,
    vgroupRequest96, vgroupRequest97, vgroupRequest98, vgroupRequest99, vgroupRequest100, vgroupRequest101,
    vgroupRequest102, vgroupRequest103, vgroupRequest104, vgroupRequest105, NULL, NULL, NULL, vgroupRequest109,
    vgroupRequest110, vgroupRequest111, vgroupRequest112, vgroupRequest113, vgroupRequest114, vgroupRequest115,
    vgroupRequest116, vgroupRequest117, NULL, NULL, NULL, NULL, vgroupRequest122, vgroupRequest123, vgroupRequest124,
    vgroupRequest125, vgroupRequest126, vgroupRequest127, vgroupRequest128, NULL, vgroupRequest130, vgroupRequest131,
    vgroupRequest132, vgroupRequest133, vgroupRequest134, vgroupRequest135, vgroupRequest136, vgroupRequest137,
    vgroupRequest138, vgroupRequest139, vgroupRequest140, vgroupRequest141, vgroupRequest142, vgroupRequest143,
    vgroupRequest144, vgroupRequest145,
};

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
    vgroupQueue[index] = (u32)vgroupRequestTable[id];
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
