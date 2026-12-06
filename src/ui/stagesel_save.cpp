#include "engine/functions.h"
#include "engine/multisio_save.h"
#include "engine/player.h"
#include "game/player_flags.h"
#include "game/fs_api.h"
#include "ui/stagesel.h"
#include "global.h"

// stagesel_save (0x0207aeec): stores the flags and the slot word of one player in the save entry of the selected file
// and writes the file.
int stagesel_save(u8 player) {
    MultiSioEntry *entry = &data_021350b0[multiSioSelect.index];
    PlayerFlags *src = &enemyTypeFlags[player];

    entry->word00 = src->flags;
    entry->b05 = src->unk_05;
    entry->h06 = src->counter;
    MIi_CpuCopy32(&gameState.slotWords[player], &entry->b48, 4);
    return Save4SwordsFile(multiSioSelect.index);
}
