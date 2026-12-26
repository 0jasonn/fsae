#include "engine/functions.h"
#include "game/rankingsave.h"
#include "game/savemedia.h"
#include "engine/backup_media.h"
#include "engine/multisio_save.h" // multiSioSelect: the save data of slot 7
#include "global.h"

// Knife_InitialSaveFileALL (0x02056a28): writes the names of the save files of slots 6, 5 and 4, the default data of
// slot 3 and the header and data of slot 7, then returns the result of the media write.
s32 Knife_InitialSaveFileALL(void) {
    const SaveEepInfo *info;
    u32 magic;
    u16 header[2];
    u16 sum;

    const void *name = initialSaveHeader;

    info = getEepInfo(6);
    writeToSaveBuffer(name, info->headerOffset, 8);
    info = getEepInfo(5);
    writeToSaveBuffer(name, info->headerOffset, 8);
    info = getEepInfo(4);
    writeToSaveBuffer(name, info->headerOffset, 8);
    info = getEepInfo(3);
    writeToSaveBuffer(saveSignatureText, info->dataOffset, info->dataSize);
    MIi_CpuCopy32(defaultSaveSystemBlock, &multiSioSelect, 0x10);
    info = getEepInfo(7);
    magic = 0x54463453;
    sum = CalcChecksum((const u16 *)&magic, 4) + CalcChecksum((const u16 *)&multiSioSelect, info->dataSize);
    header[0] = sum;
    header[1] = (u16)(0x10000 - sum);
    writeToSaveBuffer(&multiSioSelect, info->dataOffset, info->dataSize);
    writeToSaveBuffer(header, info->headerOffset, 8);
    return Knife_mediaWrite();
}
