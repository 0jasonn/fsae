#ifndef KNIFE_COMM_COMM_PARENTINFO_H
#define KNIFE_COMM_COMM_PARENTINFO_H

#include "types.h"
#include "knife/comm/wm_bssdesc.h"

// The first 8 bytes of the user game info of a Four Swords parent (magic 0x464e4b = "KNF"); the data given by the
// caller follows. The manager also fills one for WM_SetGameInfo.
typedef struct KnifeGameInfo {
    u32 magic;       // 0x00: 0x464e4b ("KNF")
    u16 maxChildren; // 0x04
    u16 childCount;  // 0x06
} KnifeGameInfo;

// Knife::Comm::ParentInfo (0xd0 bytes): a wireless parent found by a scan. Its constructor is a plain
// function and its destructors are named slots (dtor, and deletingDtor, which also frees the object).
namespace Knife {
namespace Comm {

class ParentInfo {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);
    BOOL isValid(void) const;
    u16 getMaxPlayers(void) const;
    u16 getCurrentPlayers(void) const;
    s32 getUserGameInfoSize(void) const;
    const void *getUserGameInfo(void) const;
    void cleanup(void);
    void decrementTTL(void);
    const KnifeGameInfo *getKnifeGameInfo(void) const { return (const KnifeGameInfo *)bssDesc.gameInfo.userGameInfo; }

    WMBssDesc bssDesc;         // 0x04: the beacon the entry was filled from
    u8 emptyFlag;              // 0xc4: set by cleanup, cleared by a valid scan result
    u8 unk_c5[3];
    s32 linkLevel;              // 0xc8
    s32 ttl;                   // 0xcc: time to live, decremented by decrementTTL
};

}
}

extern "C" {
void *Knife_Comm_ParentInfo_ParentInfo(void *self);
extern void *_ZTVN5Knife4Comm10ParentInfoE[]; // the first slot is entry 2
void *_ZN5Knife4Comm10ParentInfo4dtorEv(void *self); // the destructor as a function, for the array
}

#endif
