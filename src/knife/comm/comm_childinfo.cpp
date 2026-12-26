#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_childinfo_api.h"

// Knife::Comm::ChildInfo::ChildInfo (0x02092310): sets the vtable and cleans up. Plain function taking self.

extern char Knife_Comm_ChildInfo_vtable[]; // ChildInfo vtable (rodata)

extern "C" void Knife_Comm_ChildInfo_cleanup(void *self);

void *Knife_Comm_ChildInfo_ChildInfo(void *self) {
    *(void **)self = Knife_Comm_ChildInfo_vtable;
    Knife_Comm_ChildInfo_cleanup(self);
    return self;
}
