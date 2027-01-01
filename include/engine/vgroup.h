#ifndef ENGINE_VGROUP_H
#define ENGINE_VGROUP_H

// VGroup module (src/engine/vgroup.cpp): slot table and request queue shared by its functions.
#include "engine/functions.h"

// One VGroup slot (original name VGROUP_). The table starts at vgroupSlots; the line slots are from index 8 on.
typedef struct VGROUP_ {
    u8 state; // low 6 bits: index of the first slot of the group; bit 7 set while the group is in use
    u8 link;  // number of objects that reference this slot
    u8 id;    // group id (low byte of the u16 at offset 2)
    u8 count; // number of slots in the group (high byte of the u16 at offset 2)
} VGROUP_;

extern VGROUP_ vgroupSlots[];
extern u8 vgroupSlotsEnd[];   // end of the slot table (vgroupSlotsEnd)
extern VGROUP_ vgroupLines[]; // line slots, from index 8 (vgroupLines)
extern u32 vgroupQueue[];     // pending requests per slot (vgroupQueue)

// One entry of a group's request list: the resource id (low 24 bits; bit 31: one more entry follows) and its size.
typedef struct VGroupRequest {
    u32 key;
    u32 size; // filled in from the resource when it is 0
} VGroupRequest;
extern const VGroupRequest *vgroupRequestTable[]; // request list per group id (0x92 ids)
extern const u16 vgroupIdTable[][6];              // src/engine/vgroup_id_table.cpp
u32 VGroupLoadWait(Entity *e); // 0x020811a8, nonzero while the VRAM group load is pending

#endif
