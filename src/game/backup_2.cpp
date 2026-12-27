#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"
#include "game/savemedia.h"
#include "knife/app/knife_power.h"
#include "game/backup.h"
#include "knife/app/knife_app.h"

// Save media (backup) unit 2. Address -> name:
//   0x020565e8 Knife_fatRead (original name, matches)

s32 Knife_fatRead(u16 slot, _SAVEHEADER *header) {
    s32 result;

    readFromSaveBuffer((u32 *)header, slot, 8);
    result = checkFatData(header);
    switch (result) {
    case 0:
        return 6;
    case 1:
        return 8;
    case 2:
        return 0;
    }
    return result;
}

// Save media unit 10 (module backup). Address -> name:
//   0x0205663c Knife_loadSaveFile (provisional, was Knife_loadSaveFile)

#define SAVE_LOAD_STATE (*(SaveLoadState *)&saveLoadState)

extern u32 lastLoadedSaveSlot; // slot whose file was loaded last
extern const char saveSlot1Path[]; // file path of slot 1
extern const char saveSlot2Path[]; // file path of slot 2

s32 Knife_readSaveFile(void *buffer, const char *path);

u32 Knife_loadSaveFile(u32 slot) {
    const char *path;
    Knife::PowerManager *manager;
    u32 bootType;
    u32 result;

    bootType = OS_GetBootType();
    result = 0;
    manager = (Knife::PowerManager *)Knife_GetPowerManager();
    if (bootType == 3) {
        if (slot == 1) {
            path = saveSlot1Path;
        } else if (slot == 2) {
            path = saveSlot2Path;
        }
        if (SAVE_LOAD_STATE.loaded != 0 && lastLoadedSaveSlot == slot) {
            return 0;
        }
        lastLoadedSaveSlot = slot;
        manager->lockSleep();
        result = Knife_readSaveFile(KnifeApp_getInstance()->saveBuffer, path);
        manager->unlockSleep();
    }
    return result;
}

void readFromSaveBuffer(u32 *buffer, u16 index, s32 size) {
    size /= 8;
    index >>= 3;
    s32 count = size;
    size--;
    if (count <= 0) {
        return;
    }
    do {
        ReadSaveBufferDword(index, (u16 *)buffer);
        index++;
        buffer += 2;
    } while (size-- > 0);
}
