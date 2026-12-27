#include "engine/functions.h"
#include "global.h"
#include "game/fs_api.h"
#include "engine/multisio_save.h"

// Save files of the three slots (module fs), on top of the save media code (backup.cpp).
// Save slot table: saveSlots, 0x50 bytes per slot, 3 slots (MultiSioEntry in engine/multisio_save.h).

extern "C" void clearSaveData(u8 slot);
extern "C" void fsCreateFile(u8 slot);
s32 Knife_readMediaFlagged(u8 slot, u32 *block);        // C++
s32 Knife_writeMediaFlagged(u8 slot, const u32 *data); // C++
void DeleteSaveFile(u8 slot);                           // C++

// fsUpdateStatus(unsigned char) (0x020a723c, invented name): reads the file status of a slot into the status byte,
// clearing the slot for the statuses 3, 4, 6 and 8
void fsUpdateStatus(u8 slot) {
    s32 status;

    slot &= 7;
    status = Knife_readMediaFlagged(slot, (u32 *)&saveSlots[slot]);
    switch (status) {
    case 3:
    case 4:
    case 6:
    case 8:
        clearSaveData(slot);
        break;
    }
    saveSlots[slot].status = status;
}

// clearSaveData(unsigned char) (0x020a72b0): clears a slot (masked to 0 to 7) and sets its two flags
void clearSaveData(u8 slot) {
    slot &= 7;
    MemClearFast(&saveSlots[slot], 0x50);
    saveSlots[slot].unk_2c = 1;
    saveSlots[slot].unk_2d = 1;
}

// fsFileCount() (0x020a72f0): number of saved files (the three slot checks summed, truncated to a byte)
u8 fsFileCount(void) {
    u8 count;

    count = fsFileCheck(0) + fsFileCheck(1);
    return (u8)(count + fsFileCheck(2));
}

// fsFileCheck(unsigned char) (0x020a7324): 1 when the slot (below 3) holds a file, 0 otherwise
s32 fsFileCheck(u8 slot) {
    s8 status;

    if (slot < 3) {
        status = saveSlots[slot].status;
        if (status == 0x80 || status == 0) {
            if (saveSlots[slot].str08[0] != 0) {
                return 1;
            }
        }
    }
    return 0;
}

// fsCopyFile(unsigned char, unsigned char) (0x020a7370): copies the save slot srcSlot to dstSlot when the source has no
// status, then marks the destination as a copy (status 7) when it already has one
void fsCopyFile(u8 srcSlot, u8 dstSlot) {
    srcSlot &= 7;
    dstSlot &= 7;
    fsSaveBegin();
    fsUpdateStatus(srcSlot);
    if (saveSlots[srcSlot].status == 0) {
        Knife_writeMediaFlagged(dstSlot, (const u32 *)&saveSlots[srcSlot]);
    }
    fsUpdateStatus(dstSlot);
    if (saveSlots[dstSlot].status != 0) {
        saveSlots[dstSlot].status = 7;
    }
    fsSaveEnd();
}

// fsDeleteFile(unsigned char) (0x020a73ec): deletes the file of a slot and clears the slot
void fsDeleteFile(u8 slot) {
    fsSaveBegin();
    DeleteSaveFile(slot);
    clearSaveData(slot);
    fsSaveEnd();
}

// Marks save slot (bits 0-2 of flags) as written and writes it to the media. With bits 6 or 7 set, the caller does
// fsSaveBegin and fsSaveEnd itself.
s32 Save4SwordsFile(u8 flags) {
    u8 saveFlags = flags & 0xc0;
    flags &= 7;
    u8 slot = flags;
    u8 status = 0x21;
    s32 result;
    if (saveFlags == 0) {
        fsSaveBegin();
    }
    saveSlots[slot].unk_04 = status;
    saveSlots[slot].status = (s8)(status - 0xa1);
    result = Knife_writeMediaFlagged(slot, (const u32 *)&saveSlots[slot]);
    if (saveFlags == 0) {
        fsSaveEnd();
    }
    return result;
}

// fsCreateFile(unsigned char) (0x020a7480, invented name): sets the two flags of a slot, writes the file with the 0x80
// bit set and updates the status
void fsCreateFile(u8 slot) {
    saveSlots[slot].unk_2c = 1;
    saveSlots[slot].unk_2d = 1;
    fsSaveBegin();
    slot |= 0x80;
    Save4SwordsFile(slot);
    fsUpdateStatus(slot);
    fsSaveEnd();
}

// fsSaveBegin() (0x020a74cc): empty hook before a save operation
void fsSaveBegin(void) {
}

// fsSaveEnd() (0x020a74d0): empty hook after a save operation
void fsSaveEnd(void) {
}

// fsLoadFiles() (0x020a74d4): refreshes the status of the three slots
void fsLoadFiles(void) {
    fsSaveBegin();
    fsUpdateStatus(0);
    fsUpdateStatus(1);
    fsUpdateStatus(2);
    fsSaveEnd();
}
