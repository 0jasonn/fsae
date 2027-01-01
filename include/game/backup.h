#ifndef GAME_BACKUP_H
#define GAME_BACKUP_H

#include "engine/entity.h"

// saveLoadState: save load state. +04 set once a file is in the save buffer, +08 its length.
typedef struct SaveLoadState {
    void *buffer;
    u32 loaded;
    u32 fileLength;
} SaveLoadState;

s8 ReadCartInfo(u32 *data);                 // ReadCartInfo(unsigned long*), 0x02056188 (src/game/backup.cpp)
s32 Knife_writeSystemBlock(const u32 *data); // 0x02056174 (src/game/backup.cpp)
void *Knife_getSaveLoadState(void);

extern u32 defaultSaveSystemBlock[4]; // default save header ("S4FT"), in zelda_ram_initialize.cpp

#endif
