#ifndef KNIFE_COMM_WIRELESS_MANAGER_H
#define KNIFE_COMM_WIRELESS_MANAGER_H

#include "types.h"
#include "knife/comm/comm_parentinfo.h"
#include "sdk/wm/wm_standard.h"
#include "sdk/wm/wm_datasharing.h"
#include "knife/comm/knife_comm_icon.h"

// WmScanExParam (the WM_StartScanEx parameter block) is in sdk/wm/wm_standard.h.

namespace Knife {
namespace Comm {

// Knife::Comm::WirelessManager (the singleton returned by Knife_Comm_WirelessManager_getInstance). Most of its
// functions are plain functions that take the manager as their first argument. So is its constructor; its destructors
// are named slots (dtor, and deletingDtor, which also frees the object).
class WirelessManager {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);

    s32 getState() const;
    BOOL connect(const ParentInfo *parent, unsigned long size, const void *data);
    BOOL startParent(int maxPlayers, unsigned long childDataSize, const void *userInfo, unsigned long userInfoSize);
    const ParentInfo *getScanResult(int index) const;
    u32 getSharedDataSize() const;
    const void *getSharedData(int index) const;
    u32 getReceivedAIDs() const;

    u8 unk_0004[0x20 - 0x04];
    KnifeGameInfo gameInfo;                // 0x20: the game info handed to WM_SetGameInfo, with the caller's data behind it
    u8 userInfo[0xa0 - 0x28];              // 0x28
    u16 sendAids;                          // 0xa0: head of the data set given to WM_StepDataSharing (see WmDataSet)
    u16 sendReceived;                      // 0xa2
    u8 sendData[0x1a0 - 0xa4];             // 0xa4
    WmParentParam parentParam;             // 0x1a0: argument of WM_SetParentParameter
    WmDataSharing dataSharing;             // 0x1e0
    WMBssDesc bssDesc;                     // 0xa00: beacon of the parent to connect to
    WmDataSet recvData;                    // 0xac0: data set received by WM_StepDataSharing
    WmScanExParam scanParam;               // 0xcc0: parameter block of WM_StartScanEx
    ParentInfo parents[16];   // 0xd04: the 16 parent entries found by scanning (0xd0 bytes each)
    ChildInfo children[15];                // 0x1a04
    u32 sharedData[16];                         // 0x1c5c: shared data address of each AID, 0 when nothing arrived
    void *allocator;                       // 0x1c9c: the allocator given to init (WmAllocatorIface, non-NULL once initialized)
    void *wmWorkBuffer;                            // 0x1ca0: 0xf00-byte buffer given to WM_Init
    void *scanBuffer;                            // 0x1ca4: 0x400-byte buffer (scan results)
    void *recvBuf;                         // 0x1ca8
    void *sendBuf;                         // 0x1cac
    u32 recvSize;                          // 0x1cb0
    s32 sendSize;                          // 0x1cb4
    u8 scanMode;                           // 0x1cb8
    u8 endScanRequest;                     // 0x1cb9: set by requestEndScan while scanning
    u8 unk_1cba[0x1cbc - 0x1cba];
    s32 channel;                           // 0x1cbc: channel index used by stepNextChannel
    s32 lowestBusyLevel;                         // 0x1cc0: best measured level (MeasureChannel callback)
    s32 state;                             // 0x1cc4: the state machine index (0 to 15)
    s32 maxLevel;                          // 0x1cc8: the largest linkLevel of the parent entries
    u8 entryFlag;                          // 0x1ccc: the flag given to setEntry (also set from entryEnabled when connecting)
    u8 unk_1ccd;
    u16 channelMask;                       // 0x1cce: allowed channels (set by the enable callback)
    u16 tgid;                            // 0x1cd0: WM_SetGameInfo argument (unk4)
    u8 unk_1cd2[0x1cd4 - 0x1cd2];
    s32 childDataSize;                            // 0x1cd4
    s32 stateStep;                             // 0x1cd8: the step inside a state
    u8 callPending;                        // 0x1cdc: an SDK call is pending (set after a started call, cleared by its callback; Knife_Comm_WirelessManager_isCallPending returns it)
    u8 noDataFlag;                           // 0x1cdd: frame flag
    u16 connectedAids;                     // 0x1cde
    u16 receivedAidMask;                         // 0x1ce0
    u8 unk_1ce2[2];
    s32 connectPhase;                      // 0x1ce4: connect phase (StartConnect and StartMP callbacks)
    s32 unk_1ce8;                          // 0x1ce8: cleared by init
};

}
}

typedef Knife::Comm::WirelessManager WirelessManagerWork;

extern "C" {
BOOL Knife_Comm_WirelessManager_init(void *self, void *allocatorPtr, u32 dmaNo);
BOOL Knife_Comm_WirelessManager_handleResult(void *self, s32 code, s32 flag, const char *name); // src/knife/comm/wirelessmanager.cpp
}

#endif
