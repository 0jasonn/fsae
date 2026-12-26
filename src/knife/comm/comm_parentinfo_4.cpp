#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_parentinfo.h"

// Knife::Comm::ParentInfo::ParentInfo (0x020922f0): sets the vtable and cleans up. Plain function taking self.


void *Knife_Comm_ParentInfo_ParentInfo(void *self) {
    Knife::Comm::ParentInfo *info;

    info = (Knife::Comm::ParentInfo *)self;
    info->vtbl = (void *)Knife_Comm_ParentInfo_vtable;
    info->cleanup();
    return self;
}
