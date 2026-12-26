#include "engine/functions.h"
#include "game/rankingsave.h"
#include "game/savemedia.h"
#include "engine/backup_media.h"
#include "engine/multisio_save.h" // multiSioSelect: the save data of slot 7
#include "global.h"

// The first words of a SaveEepInfo entry as this code reads them.
typedef struct EepWords {
    u16 w0;
    u16 w2;
    u16 w4;
    u16 w6;
} EepWords;

// Knife_InitialSaveFileALL (0x02056a28): writes the names of the save files of slots 6, 5 and 4, the default data of
// slot 3 and the header and data of slot 7, then returns the result of the media write.
s32 Knife_InitialSaveFileALL(void) {
    const EepWords *info;
    u32 magic;
    u16 header[2];
    u16 sum;

    const void *name = initialSaveHeader;

    info = (const EepWords *)getEepInfo(6);
    writeToSaveBuffer(name, info->w2, 8);
    info = (const EepWords *)getEepInfo(5);
    writeToSaveBuffer(name, info->w2, 8);
    info = (const EepWords *)getEepInfo(4);
    writeToSaveBuffer(name, info->w2, 8);
    info = (const EepWords *)getEepInfo(3);
    writeToSaveBuffer(saveSignatureText, info->w6, info->w0);
    MIi_CpuCopy32(defaultSaveSystemBlock, &multiSioSelect, 0x10);
    info = (const EepWords *)getEepInfo(7);
    magic = 0x54463453;
    sum = CalcChecksum((const u16 *)&magic, 4) + CalcChecksum((const u16 *)&multiSioSelect, info->w0);
    header[0] = sum;
    header[1] = (u16)(0x10000 - sum);
    writeToSaveBuffer(&multiSioSelect, info->w6, info->w0);
    writeToSaveBuffer(header, info->w2, 8);
    return Knife_mediaWrite();
}
