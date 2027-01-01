#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"
#include "engine/backup_media.h"
#include "game/backup.h"
#include "game/savemedia.h"
#include "types.h"
#include "knife/app/knife_power.h"
#include "knife/app/knife_app.h"
#include "knife/app/knife_manual.h"
#include "engine/multisio_save.h"   // multiSioSelect: the save data of slot 7
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_open.h"
#include "sdk/fs/fs_path.h"

// Save media (module backup): the save file headers and their checksums, the save buffer in RAM and the NAND files it
// is loaded from and written to.

// Header of a slot that holds no save: checks that are complements and the magic
static const u8 deletedSaveHeader[8] = {0xff, 0xff, 0xff, 0xff, 'D', 'e', 'l', 'F'};
static const u8 initialSaveHeader[8] = {0xff, 0xff, 0xff, 0xff, 'I', 'N', 'I', 'T'};
// Text of slot 3, by which a save file is recognised
static const char saveSignatureText[] = "A LINK TO THE PAST & 4 SWORDS,64";
// Data size, header offset, unk_04 and data offset in the save buffer of each slot
static const SaveEepInfo saveEepInfoTable[8] = {
    {0, 0x20, 0xffff, 0x70, {0xff, 0xff, 0xff, 0xff}},
    {0, 0x20, 0xffff, 0xc0, {0xff, 0xff, 0xff, 0xff}},
    {0, 0x20, 0xffff, 0x110, {0xff, 0xff, 0xff, 0xff}},
    {0x20, 0xffff, 0xffff, 0, {0xff, 0xff, 0xff, 0xff}},
    {0x50, 0x30, 0x30, 0x70, {0x70, 0, 0xff, 0xff}},
    {0x50, 0x40, 0x40, 0xc0, {0xc0, 0, 0xff, 0xff}},
    {0x50, 0x50, 0x50, 0x110, {0x10, 0x1, 0xff, 0xff}},
    {0x10, 0x20, 0x20, 0x60, {0x60, 0, 0xff, 0xff}},
};
static u32 lastLoadedSaveSlot = 1; // slot whose file was loaded last

s32 Knife_readSaveFile(void *buffer, const char *path);
s32 Knife_checkFileSpace(s32 fileSize, const char *path);
s32 NAND_CreateDirectory(const char *path);

// Returns the checksum of size bytes: the sum of each halfword XORed with the number of bytes left.
u16 CalcChecksum(const u16 *data, s32 size) {
    u32 sum = 0;

    if (size != 0) {
        do {
            sum += *data++ ^ size;
            size -= 2;
        } while (size != 0);
    }
    return (u16)sum;
}

// Writes the save data of game slot `slot` (entry slot | 4 of the save table).
s32 Knife_writeMediaFlagged(u8 slot, const u32 *data) {
    return Knife_WriteToMedia((u8)(slot | 4), data);
}

// Reads the save data of game slot `slot` (entry slot | 4 of the save table).
s32 Knife_readMediaFlagged(u8 slot, u32 *data) {
    return ReadFromMedia((u8)(slot | 4), data);
}

// Writes the system block (entry 7, multiSioSelect) to the media; data is not used.
s32 Knife_writeSystemBlock(const u32 *data) {
    return Knife_WriteToMedia(7, data);
}

// Reads the system block (entry 7) into data and returns the load result.
s8 ReadCartInfo(u32 *data) {
    return (s8)ReadFromMedia(7, data);
}

// Marks game slot `slot` as deleted and saves the buffer to the media.
void DeleteSaveFile(u8 slot) {
    const SaveEepInfo *info = getEepInfo((u8)(slot | 4));

    writeToSaveBuffer(deletedSaveHeader, info->headerOffset, 8);
    Knife_mediaWrite();
}

// Loads the save at start: the first save file, else the second (then written back), and creates the initial save when
// there is no file. Returns FALSE when that fails.
BOOL BackupMediaInitialize(void) {
    const SaveEepInfo *info;
    s32 status;
    s32 firstStatus;
    s32 result;

    firstStatus = Knife_loadSaveFile(1);
    if (firstStatus == 0 && SAVE_LOAD_STATE.fileLength == 0x800) {
        info = getEepInfo(3);
        if (Knife_mediaVerify(info->dataOffset, (const u32 *)saveSignatureText, info->dataSize) == 0) {
            SAVE_LOAD_RESULT = FSResultToKnifeFsResult(firstStatus);
            return TRUE;
        }
    }
    status = Knife_loadSaveFile(2);
    if (status == 0 && SAVE_LOAD_STATE.fileLength == 0x800) {
        info = getEepInfo(3);
        if (Knife_mediaVerify(info->dataOffset, (const u32 *)saveSignatureText, info->dataSize) == 0) {
            SAVE_LOAD_RESULT = FSResultToKnifeFsResult(status);
            Knife_mediaWrite();
            return TRUE;
        }
    }
    result = FSResultToKnifeFsResult(status);
    SAVE_LOAD_RESULT = result;
    if (result == 3 || (u32)result == 4) {
        return FALSE;
    }
    {
        BOOL notInitial;

        notInitial = FALSE;
        if (status != 0xb) {
            notInitial = TRUE;
        }
        if (status == 0xb) {
            status = Knife_InitialSaveFileALL();
        }
        SAVE_LOAD_RESULT = FSResultToKnifeFsResult(status);
        if (notInitial) {
            SAVE_LOAD_RESULT = 1;
            return FALSE;
        }
    }
    return TRUE;
}

// ReadFromMedia(u8 slot, u32 *data) (0x020562ec): reads the save of a slot into data, trying slot 1 and then slot 2.
// Returns the load result code (also kept in the save load state).
s32 ReadFromMedia(u8 slot, u32 *data) {
    u32 header[2];
    const SaveEepInfo *info;
    BOOL retry;
    BOOL failed;
    s32 loadResult;
    s32 fatStatus;

    SAVE_LOAD_RESULT = 0;
    retry = FALSE;
    failed = FALSE;
    info = getEepInfo(slot);
    if (Knife_loadSaveFile(1) == 0) {
        fatStatus = Knife_fatRead(info->headerOffset, (_SAVEHEADER *)header);
        switch (fatStatus) {
        case 0:
            readFromSaveBuffer(data, info->dataOffset, info->dataSize);
            if (isAccordData((_SAVEHEADER *)header, data, info->dataSize) != 0) {
                SAVE_LOAD_RESULT = 0;
                return 0;
            }
            retry = TRUE;
            break;
        case 8:
            SAVE_LOAD_RESULT = 8;
            return 8;
        case 6:
            retry = TRUE;
            break;
        }
    }
    loadResult = Knife_loadSaveFile(2);
    if (loadResult == 0) {
        fatStatus = Knife_fatRead(info->headerOffset, (_SAVEHEADER *)header);
        switch (fatStatus) {
        case 0:
            readFromSaveBuffer(data, info->dataOffset, info->dataSize);
            if (isAccordData((_SAVEHEADER *)header, data, info->dataSize) != 0) {
                Knife_mediaWrite();
                SAVE_LOAD_RESULT = 0;
                return 0;
            }
            failed = TRUE;
            break;
        case 8:
            Knife_mediaWrite();
            SAVE_LOAD_RESULT = 8;
            return 8;
        case 6:
            failed = TRUE;
            break;
        }
    }
    MIi_CpuClear32(0, data, info->dataSize);
    if (SAVE_LOAD_RESULT != 6) {
        SAVE_LOAD_RESULT = FSResultToKnifeFsResult(loadResult);
    }
    if (failed || retry) {
        SAVE_LOAD_RESULT = 6;
    }
    return SAVE_LOAD_RESULT;
}

// First words of a save FAT header: two 16-bit checks and the 4-byte magic.
typedef struct SaveHeaderWords {
    u16 check0;
    u16 check1;
    u32 magic;
} SaveHeaderWords;

// Tells whether a save header fits its data: the two check words and the magic "S4FT".
s32 isAccordData(_SAVEHEADER *header, const u32 *data, s32 size) {
    SaveHeaderWords *words = (SaveHeaderWords *)header;
    u16 sum = CalcChecksum((const u16 *)&words->magic, 4) + CalcChecksum((const u16 *)data, size);

    if (words->check0 != sum || words->check1 != (u16)(0x10000 - sum) || words->magic != 0x54463453) {
        return 0;
    }
    return 1;
}

// Classifies a save header: 2 for saved data ("S4FT"), 1 for a deleted or new one ("DelF", "INIT"), 0 for a broken one.
s32 checkFatData(_SAVEHEADER *header) {
    SaveHeaderWords *words = (SaveHeaderWords *)header;

    if (words->magic == 0x466c6544) { // "DelF"
        goto checkAnd;
    }
    if (words->magic == 0x54463453) { // "S4FT"
        goto checkSum;
    }
    if (words->magic == 0x54494e49) { // "INIT"
        goto checkAnd;
    }
    goto invalid;

checkSum:
    return (words->check0 + words->check1 != 0x10000) ? 0 : 2;
checkAnd:
    return (words->check0 & words->check1) == 0xffff ? 1 : 0;
invalid:
    return 0;
}

// Slot table entry, slots 0..7 (the table saveEepInfoTable has 0x0c bytes per slot).
const SaveEepInfo *getEepInfo(u8 slot) {
    return &saveEepInfoTable[slot & 7];
}

// Knife_mediaVerify (0x0205657c): verifies the eight-byte blocks of a save file against the data; 1 on the first
// difference. `slot` is the start offset in bytes and `size` the length in bytes.
s32 Knife_mediaVerify(u16 slot, const u32 *data, s32 size) {
    size /= 8;
    slot >>= 3;
    s32 count = size;
    size--;
    if (count > 0) {
        do {
            if (VerifySaveBufferDword(slot, (u16 *)data) != 0) {
                return 1;
            }
            slot++;
            data += 2;
        } while (size-- > 0);
    }
    return 0;
}

// Reads the header at byte offset `slot` of the save buffer; returns 0 for saved data, 8 for a deleted or new slot, 6
// for a broken header.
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

// Reads save file 1 or 2 into the save buffer unless it is already there. Does nothing when the boot type is not NAND
// (3).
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
            path = "dataPub:/savedata/all.dat";
        } else if (slot == 2) {
            path = "dataPub:/savedata/backup.dat";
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

// Copies size bytes from byte offset index of the save buffer, eight at a time.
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

// Writes the save buffer to both save files on NAND; returns 0, or an error code when there is no room or writing
// fails.
s32 Knife_mediaWrite(void) {
    Knife::PowerManager *manager;
    u32 bootType;
    s32 result;

    manager = (Knife::PowerManager *)Knife_GetPowerManager();
    bootType = OS_GetBootType();
    if (bootType == 3) {
        manager->lockSleep();
        result = Knife_checkFileSpace(0x800, "dataPub:/savedata/all.dat");
        if (result != 0) {
            manager->unlockSleep();
            return result;
        }
        NAND_CreateDirectory("dataPub:/savedata/");
        result = NAND_SaveFile("dataPub:/savedata/all.dat", KnifeApp_getInstance()->saveBuffer, 0x800);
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
        result = Knife_checkFileSpace(0x800, "dataPub:/savedata/all.dat");
        if (result != 0) {
            manager->unlockSleep();
            return result;
        }
        result = NAND_SaveFile("dataPub:/savedata/backup.dat", KnifeApp_getInstance()->saveBuffer, 0x800);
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

// Writes the save header (checksum and its complement) and the save data of a slot to the media.
// The slot 7 area is written first, then the data of the requested slot unless it is 7.
s32 Knife_WriteToMedia(u8 slot, const u32 *data) {
    u32 magic;
    u16 header[2];
    u16 checksum;
    const SaveEepInfo *info;
    s32 result;

    info = getEepInfo(7);
    magic = 0x54463453;
    checksum = CalcChecksum((const u16 *)&magic, 4) + CalcChecksum((const u16 *)&multiSioSelect, info->dataSize);
    header[0] = checksum;
    header[1] = 0x10000 - checksum;
    writeToSaveBuffer(&multiSioSelect, info->dataOffset, info->dataSize);
    writeToSaveBuffer(header, info->headerOffset, 8);

    if (slot != 7) {
        info = getEepInfo(slot);
        magic = 0x54463453;
        checksum = CalcChecksum((const u16 *)&magic, 4) + CalcChecksum((const u16 *)data, info->dataSize);
        header[0] = checksum;
        header[1] = 0x10000 - checksum;
        writeToSaveBuffer((const void *)data, info->dataOffset, info->dataSize);
        writeToSaveBuffer(header, info->headerOffset, 8);
    }
    result = FSResultToKnifeFsResult(Knife_mediaWrite());
    SAVE_LOAD_RESULT = result;
    return result;
}

// Writes the initial header of game slot `slot` into the save buffer; does nothing when bit 6 or 7 of slot is set.
void Knife_InitialSaveFile(u8 slot) {
    const u8 *name = initialSaveHeader;
    const SaveEepInfo *info;

    if ((slot & 0xc0) != 0) {
        return;
    }
    info = getEepInfo((u8)(slot | 4));
    writeToSaveBuffer(name, info->headerOffset, 8);
}

// Provisional name. Program successive eight-byte blocks from the buffer.
void writeToSaveBuffer(const void *buffer, u16 value, s32 size) {
    size /= 8;
    value >>= 3;
    s32 count = size;
    size--;
    if (count <= 0) {
        return;
    }
    do {
        ProgramSaveBufferDwordEx(value, (u16 *)buffer);
        value++;
        buffer = (const u8 *)buffer + 8;
    } while (size-- > 0);
}

// Sets up a new save: the initial header of slots 6, 5 and 4, the signature text of slot 3 and the default system block
// (slot 7), then returns the result of the media write.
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

// Creates the directory of the path; true when it was created or already exists.
s32 NAND_CreateDirectory(const char *path) {
    if (FS_CreateDirectoryAuto(path, 3) != 0) {
        return 1;
    }
    return FS_GetArchiveResultCode(path) == 8;
}

// NAND_SaveFile (0x02056b74): creates the file, writes the buffer to it asynchronously and waits for the write when
// the async state asks for it.
s32 NAND_SaveFile(const char *path, void *buffer, u32 size) {
    FSFile file;

    FS_InitFile(&file);
    FS_CreateFile(path, 3);
    if (FsFile_OpenPath(&file, path, 2) == 0) {
        return FS_GetArchiveResultCode(path);
    }
    FS_SetFileLength(&file, 0);
    FS_WriteFileAsync(&file, buffer, size);
    if (FS_IsBusy(&file)) {
        do {
            if (backupAsyncState == 1) {
                backupAsyncState = 3;
                FS_WaitAsync(&file);
                break;
            }
        } while (FS_IsBusy(&file));
    }
    if (backupAsyncState == 3) {
        backupAsyncState = 4;
    }
    FS_CloseFile(&file);
    SAVE_LOAD_STATE.loaded = 0;
    return 0;
}

// Reads the whole file at path into buffer and notes its length; returns 0 or the archive result code.
s32 Knife_readSaveFile(void *buffer, const char *path) {
    FSFile file;
    s32 opened;
    u32 length;

    FS_InitFile(&file);
    opened = FsFile_OpenPath(&file, path, 1);
    if (opened == 0) {
        return FS_GetArchiveResultCode(path);
    }
    length = FS_GetFileLength(&file);
    SAVE_LOAD_STATE.fileLength = length;
    FS_ReadFile(&file, buffer, length);
    FS_CloseFile(&file);
    SAVE_LOAD_STATE.loaded = 1;
    return 0;
}

// The save buffer is the u16 table at KnifeApp + 0x4b0, four halfwords per dword index.
s32 ReadSaveBufferDword(u16 index, u16 *data) {
    u16 base = index * 4;
    u32 i;

    for (i = 0; i < 4; i++) {
        data[i] = (&KnifeApp_getInstance()->saveBuffer[base])[i];
    }
    return 0;
}

// Checks the four halfwords at index and returns 1 on the first mismatch.
s32 VerifySaveBufferDword(u16 index, u16 *data) {
    u32 wordIndex;
    const KnifeApp *appBase;

    appBase = (const KnifeApp *)KnifeApp_getInstance();
    wordIndex = (u32)index << 2;
    if (data[0] != appBase->saveBuffer[wordIndex]) {
        goto mismatch;
    }
    appBase = (const KnifeApp *)KnifeApp_getInstance();
    if (data[1] != *(const u16 *)((u8 *)appBase->saveBuffer + (wordIndex + 1) * 2)) {
        goto mismatch;
    }
    appBase = (const KnifeApp *)KnifeApp_getInstance();
    if (data[2] != *(const u16 *)((u8 *)appBase->saveBuffer + (wordIndex + 2) * 2)) {
        goto mismatch;
    }
    appBase = (const KnifeApp *)KnifeApp_getInstance();
    if (data[3] == *(const u16 *)((u8 *)appBase->saveBuffer + (wordIndex + 3) * 2)) {
        return 0;
    }
mismatch:
    return 1;
}

// Writes four halfwords to block `index` (8 bytes each) of the save buffer.
void ProgramSaveBufferDwordEx(u16 index, u16 *data) {
    u16 base = index * 4;
    u32 i;

    for (i = 0; i < 4; i++) {
        *(u16 *)((u8 *)KnifeApp_getInstance()->saveBuffer + base * 2 + i * 2) = data[i];
    }
}

// Returns 0 when there is room for a file of fileSize bytes at path, 7 when not, 10 when the archive cannot be queried.
s32 Knife_checkFileSpace(s32 fileSize, const char *path) {
    FSArchiveResource resource;

    if (FS_GetArchiveResource(path, &resource) == 0) {
        return 10;
    }
    if (FS_HasEnoughSpaceToCreateFile(&resource, path, fileSize) != 0) {
        return 0;
    }
    return 7;
}

// Turns a file system result into the save code's result: 0 for success, 3 for 14, 4 for 10, 1 for any other error.
s32 FSResultToKnifeFsResult(s32 result) {
    switch (result) {
    case 0:
        return 0;
    case 14:
        return 3;
    case 10:
        return 4;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 11:
    case 12:
    case 13:
        return 1;
    }
    return 1;
}

// Returns saveLoadState (the state of the save loading, not the buffer itself).
void *Knife_getSaveLoadState(void) {
    return saveLoadState;
}
