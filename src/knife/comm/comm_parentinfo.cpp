// Knife::Comm::ParentInfo: one entry of the wireless scan results (validity, player counts, user game info, time to
// live). The constructor and destructor are in wirelessmanager.cpp.

#include "knife/comm/comm_parentinfo.h"
#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wm_bssdesc.h"

namespace Knife {
namespace Comm {

// ParentInfo::isValid() const (0x02090708): a scan result is usable when it is not empty, its info block has a valid
// length, version and checksum, and the user game info carries the "KNF" magic. (The goto gives the ROM's shared
// failure block and its instruction order.)
BOOL ParentInfo::isValid() const {
    BOOL sane;
    u16 length;
    BOOL lengthOk;
    if (emptyFlag != 0) goto fail;
    sane = 0;
    length = bssDesc.gameInfoLength;
    if (length >= 0x10 && length <= 0x80 && length == bssDesc.gameInfo.userGameInfoLength + 0x10 && bssDesc.gameInfo.magicNumber == 1) {
        lengthOk = 1;
    } else {
        lengthOk = 0;
    }
    if (lengthOk) {
        if (bssDesc.length == (u32)(length + 0x41) >> 1) {
            sane = 1;
        }
    }
    if (!sane) {
fail:
        return 0;
    }
    if (bssDesc.gameInfo.userGameInfoLength >= 8 && getKnifeGameInfo()->magic == 0x464e4b) {
        return 1;
    }
    return 0;
}

}
}

namespace Knife {
namespace Comm {

// ParentInfo::getMaxPlayers() const (0x020907a0): the stored value plus one, 0 when the info is not valid
u16 ParentInfo::getMaxPlayers(void) const {
    if (bssDesc.gameInfo.userGameInfoLength >= 8) {
        if (isValid()) {
            return getKnifeGameInfo()->maxChildren + 1;
        }
    }
    return 0;
}

// ParentInfo::getCurrentPlayers() const (0x020907d8): the stored value plus one, 0 unless the magic is present
u16 ParentInfo::getCurrentPlayers(void) const {
    if (bssDesc.gameInfo.userGameInfoLength >= 8) {
        if (getKnifeGameInfo()->magic == 0x464e4b) {
            return getKnifeGameInfo()->childCount + 1;
        }
    }
    return 0;
}

// ParentInfo::getUserGameInfoSize() const (0x02090810): the info length less the 8-byte header when the 'KNF' magic is
// present, the whole length otherwise
s32 ParentInfo::getUserGameInfoSize(void) const {
    if (bssDesc.gameInfo.userGameInfoLength >= 8) {
        if (getKnifeGameInfo()->magic == 0x464e4b) {
            return bssDesc.gameInfo.userGameInfoLength - 8;
        }
    }
    return bssDesc.gameInfo.userGameInfoLength;
}

}
}

// Knife::Comm::ParentInfo::getUserGameInfo (0x0209083c)

namespace Knife {
namespace Comm {

// ParentInfo::getUserGameInfo() const (0x0209083c): the user game info block (after the header when the magic is present)
const void *ParentInfo::getUserGameInfo(void) const {
    if (bssDesc.gameInfo.userGameInfoLength >= 8) {
        if (getKnifeGameInfo()->magic == 0x464e4b) {
            return getKnifeGameInfo() + 1;
        }
    }
    return bssDesc.gameInfo.userGameInfo;
}

}
}

// Knife::Comm::ParentInfo::setBssDesc(WMBssDesc const*, int) (0x02090868, plain symbol): cleans the entry, copies the
// scanned beacon description into the bss block that follows the vtable, marks the entry as filled and starts its
// time to live (180). The bss block (WMBssDesc, 0xc0 bytes at 0x04) is not a field of ParentInfo yet: proposed.

void Knife_Comm_ParentInfo_setBssDesc(void *self, const WMBssDesc *bssDesc, s32 level) {
    Knife::Comm::ParentInfo *info = (Knife::Comm::ParentInfo *)self;

    info->cleanup();
    ((Knife::Comm::ParentInfo *)self)->bssDesc = *bssDesc;
    info->linkLevel = level;
    info->ttl = 0xb4;
    info->emptyFlag = 0;
}

// cleanup marks the slot empty and clears the bss description block; decrementTTL counts the time to live down and
// cleans up when it runs out.

namespace Knife {
namespace Comm {

// ParentInfo::cleanup() (0x0209096c)
void ParentInfo::cleanup(void) {
    emptyFlag = 1;
    MI_CpuFill8(&bssDesc, 0, sizeof(bssDesc));
    linkLevel = 0;
    ttl = 0;
}

// ParentInfo::decrementTTL() (0x0209099c): nothing for an empty slot
void ParentInfo::decrementTTL(void) {
    if (emptyFlag != 0) {
        return;
    }
    ttl = ttl - 1;
    if (ttl > 0) {
        return;
    }
    cleanup();
}

}
}
