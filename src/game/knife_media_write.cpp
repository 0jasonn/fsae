#include "engine/functions.h"
#include "engine/backup_media.h"
#include "game/rankingsave.h"
#include "game/savemedia.h"
#include "global.h"
#include "knife/app/knife_manual.h"
#include "knife/app/knife_power.h"
#include "knife/app/knife_app.h"

extern const char saveAllSpaceCheckPath[];
extern const char saveDirectoryPath[];
extern const char saveAllWritePath[];
extern const char saveBackupSpaceCheckPath[];
extern const char saveBackupWritePath[];
s32 Knife_checkFileSpace(s32 fileSize, const char *path);
s32 NAND_CreateDirectory(const char *path);

s32 Knife_mediaWrite(void) {
    Knife::PowerManager *manager;
    u32 bootType;
    s32 result;

    manager = (Knife::PowerManager *)Knife_GetPowerManager();
    bootType = OS_GetBootType();
    if (bootType == 3) {
        manager->lockSleep();
        result = Knife_checkFileSpace(0x800, saveAllSpaceCheckPath);
        if (result != 0) {
            manager->unlockSleep();
            return result;
        }
        NAND_CreateDirectory(saveDirectoryPath);
        result = NAND_SaveFile(saveAllWritePath, KnifeApp_getInstance()->saveBuffer, 0x800);
        if (result != 0) {
            switch (result) {
            case 0xa:
                manager->unlockSleep();
                return 0xa;
            case 0xe:
                manager->unlockSleep();
                return 0xe;
            default:
                break;
            }
        }
        result = Knife_checkFileSpace(0x800, saveBackupSpaceCheckPath);
        if (result != 0) {
            manager->unlockSleep();
            return result;
        }
        result = NAND_SaveFile(saveBackupWritePath, KnifeApp_getInstance()->saveBuffer, 0x800);
        if (result != 0) {
            switch (result) {
            case 0xa:
                manager->unlockSleep();
                return 0xa;
            case 0xe:
                manager->unlockSleep();
                return 0xe;
            default:
                break;
            }
        }
        manager->unlockSleep();
    }
    return 0;
}
