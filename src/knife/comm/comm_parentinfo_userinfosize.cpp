#include "engine/functions.h"
#include "knife/comm/comm_parentinfo.h"

namespace Knife {
namespace Comm {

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
