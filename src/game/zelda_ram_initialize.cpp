#include "engine/functions.h"
#include "global.h"
#include "engine/multisio_save.h"
#include "game/backup.h"
#include "engine/zelda_ram.h"

static const u8 acceptedSaveNames[][8] = {"GoGameS"}; // accepted game names

// Default save header: the "S4FT" magic and zeros.
u32 defaultSaveSystemBlock[4] = {0x54463453};

// The ROM has two literal-pool words for multiSioSelect (the condition and the strb use one, the name loop base and the
// rewrite tail the other). A second declaration of the same C symbol in another namespace makes mwcc treat it as a
// separate object, which reproduces the second pool word; it links to the same symbol.
namespace ZeldaRamAlias { extern "C" MultiSioSelect multiSioSelect; }
// ZeldaRamInitialize (0x020826b0): validates the save header in multiSioSelect ("S4FT" magic, version at +4, game name at
// +9). Returns the 1-based index of the accepted game name (and clears its first byte), 0 when no name matches, and -1
// after a bad header was rewritten.
s32 ZeldaRamInitialize(void) {
    s32 index;
    s32 found;
    s32 result;
    s32 remaining;
    const u8 *name;
    const u8 *header;

    if (*(u32 *)multiSioSelect.unk_00 == 0x54463453 && multiSioSelect.index <= 3 && multiSioSelect.unk_05[0] == 0 &&
        multiSioSelect.unk_05[1] == 0 && multiSioSelect.unk_05[2] == 0) {
        index = found = 0;
        for (; index < 1; index++) {
            name = acceptedSaveNames[index];
            header = (const u8 *)&ZeldaRamAlias::multiSioSelect + 9;
            remaining = 7;
            for (; remaining > 0; remaining--) {
                if (*name++ != *header++) {
                    break;
                }
            }
            if (remaining == 0) {
                multiSioSelect.unk_05[4] = 0;
                found = 1;
                break;
            }
        }
        result = index + 1;
        if (found == 0) {
            result = 0;
        }
        return result;
    }
    if (ReadCartInfo((u32 *)&ZeldaRamAlias::multiSioSelect) != 0) {
        MIi_CpuCopy32(defaultSaveSystemBlock, &ZeldaRamAlias::multiSioSelect, 0x10);
        Knife_writeSystemBlock((const u32 *)&ZeldaRamAlias::multiSioSelect);
    }
    return -1;
}
