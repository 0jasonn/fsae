#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_parentinfo.h"
#include "knife/comm/wm_bssdesc.h"
#include "knife/comm/wm_work.h"

// Knife::Comm::WirelessManager::appendScanResult (0x020925e8): builds a ParentInfo from the bss description. When an
// entry with the same BSSID exists it is updated, otherwise the first empty entry is filled. In scan mode only valid
// Four Swords parents are taken.
void Knife_Comm_WirelessManager_appendScanResult(void *self, void *bssDesc, s32 linkLevel) {
    WirelessManagerWork *work = (WirelessManagerWork *)self;
    Knife::Comm::ParentInfo info;
    Knife::Comm::ParentInfo *entries;
    s32 emptySlot;
    s32 i;
    u8 *entryBssid;
    u8 bssid0, bssid1, bssid2, bssid3, bssid4, bssid5;
    BOOL same;

    info.vtbl = Knife_Comm_ParentInfo_vtable;
    info.cleanup();
    Knife_Comm_ParentInfo_setBssDesc(&info, (const WMBssDesc *)bssDesc, linkLevel);
    emptySlot = -1;
    if (work->scanMode != 0) {
        if (!info.isValid()) {
            return;
        }
        if ((info.bssDesc.gameInfo.attribute & 1) == 0) {
            return;
        }
        if ((info.bssDesc.gameInfo.attribute & 2) != 0 || info.bssDesc.gameInfo.ggid != 0x800602) {
            return;
        }
    }
    bssid0 = info.bssDesc.bssid[0];
    bssid1 = info.bssDesc.bssid[1];
    bssid2 = info.bssDesc.bssid[2];
    bssid3 = info.bssDesc.bssid[3];
    bssid4 = info.bssDesc.bssid[4];
    bssid5 = info.bssDesc.bssid[5];
    for (i = 0; i < 16; i++) {
        if (work->parents[i].emptyFlag != 0) {
            if (emptySlot < 0) {
                emptySlot = i;
            }
        } else {
            entries = work->parents;
            entryBssid = entries[i].bssDesc.bssid;
            same = entryBssid[0] == bssid0 && entryBssid[1] == bssid1 && entryBssid[2] == bssid2 &&
                   entryBssid[3] == bssid3 && entryBssid[4] == bssid4 && entryBssid[5] == bssid5;
            if (same) {
                Knife_Comm_ParentInfo_setBssDesc(&entries[i], (const WMBssDesc *)bssDesc, linkLevel);
                return;
            }
        }
    }
    if (emptySlot < 0) {
        return;
    }
    Knife_Comm_ParentInfo_setBssDesc(&work->parents[emptySlot], (const WMBssDesc *)bssDesc, linkLevel);
}
