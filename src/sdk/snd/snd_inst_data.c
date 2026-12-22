#include "global.h"
#include "types.h"
#include "sdk/snd/snd_bank.h"

// SND_GetFirstInstDataPos() (0x0201bc28): position before the first instrument of a bank.
SndInstDataPosition SND_GetFirstInstDataPos(void) {
    SndInstDataPosition position;

    position.instrumentIndex = 0;
    position.subIndex = 0;
    return position;
}

// SND_GetNextInstData(bankData, entry, position) (0x0201bc48): a plain instrument gives one record, a drum set or a key
// split one record per sub-entry
BOOL SND_GetNextInstData(const void *bankData, SndInstDataEntry *entry, SndInstDataPosition *position) {
    const SndBank *bank = (const SndBank *)bankData;

    while (position->instrumentIndex < bank->instCount) {
        u32 offset = bank->instData[position->instrumentIndex];

        entry->type = (u8)(offset & 0xff);
        offset >>= 8;
        switch (entry->type) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            entry->param = *(const SndInstParam *)((u32)bank + offset);
            position->instrumentIndex++;
            return TRUE;
        case 0x10: {
            const u8 *drumSet = (const u8 *)((u32)bank + offset);

            while (position->subIndex < drumSet[1] - drumSet[0] + 1) {
                *entry = ((const SndInstDataEntry *)(drumSet + 2))[position->subIndex];
                position->subIndex++;
                return TRUE;
            }
            break;
        }
        case 0x11: {
            const u8 *keySplit = (const u8 *)((u32)bank + offset);

            while (position->subIndex < 8) {
                if (keySplit[position->subIndex] == 0) {
                    break;
                }
                *entry = ((const SndInstDataEntry *)(keySplit + 8))[position->subIndex];
                position->subIndex++;
                return TRUE;
            }
            break;
        }
        }
        position->instrumentIndex++;
        position->subIndex = 0;
    }
    return FALSE;
}
