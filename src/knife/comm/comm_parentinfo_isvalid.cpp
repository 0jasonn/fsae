#include "knife/comm/comm_parentinfo.h"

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
