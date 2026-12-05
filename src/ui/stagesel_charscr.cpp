#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "engine/local_player_index.h"

void ssel_char_scr(u8 index) {
    u32 flags;
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    generic:
        flags = enemyTypeFlags[localPlayerIndex].flags;
        if ((flags & 0x800) == 0 && (flags & 0x8000) == 0) {
            stagesel_loadsel(0x1c4, 0x2000);
        } else if ((flags & 0x800) != 0 && (flags & 0x8000) == 0) {
            stagesel_loadsel(0x1c5, 0x2000);
        } else if ((flags & 0x800) == 0 && (flags & 0x8000) != 0) {
            stagesel_loadsel(0x1c7, 0x2000);
        } else if ((flags & 0x800) != 0 && (flags & 0x8000) != 0) {
            stagesel_loadsel(0x1c8, 0x2000);
        }
        break;
    case 4:
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && localPlayerIndex != 0) {
            u32 f4 = enemyTypeFlags[localPlayerIndex].flags;
            if ((f4 & 0x800) == 0 && (f4 & 0x8000) == 0) {
                stagesel_loadsel(0x1c4, 0x2000);
            } else if ((f4 & 0x800) != 0 && (f4 & 0x8000) == 0) {
                stagesel_loadsel(0x1c6, 0x2000);
            } else if ((f4 & 0x800) == 0 && (f4 & 0x8000) != 0) {
                stagesel_loadsel(0x1c7, 0x2000);
            } else if ((f4 & 0x800) != 0 && (f4 & 0x8000) != 0) {
                stagesel_loadsel(0x1c9, 0x2000);
            }
        } else {
            flags = enemyTypeFlags[localPlayerIndex].flags;
            if ((flags & 0x8000) == 0) {
                stagesel_loadsel(0x1c6, 0x2000);
            } else {
                stagesel_loadsel(0x1c9, 0x2000);
            }
        }
        break;
    case 5:
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && localPlayerIndex != 0) {
            goto generic;
        }
        flags = enemyTypeFlags[localPlayerIndex].flags;
        if ((flags & 0x800) == 0) {
            stagesel_loadsel(0x1c7, 0x2000);
        } else {
            stagesel_loadsel(0x1c8, 0x2000);
        }
        break;
    }
}
