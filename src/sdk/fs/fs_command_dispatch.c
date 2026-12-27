#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_command.h"

// Runs one queued command: calls the archive interface entry for the command number (FSArchive.vtbl, see
// FSArchiveVtbl) with the argument words of file->argument, then completes the command. Commands without an entry or
// outside the table fail with 4. The event commands (9-12, 17, 18) return 0 without completing anything.
//
// Archive interface entries (FSArchiveVtbl.command[n]) by argument shape: FsCmdFileN takes (arc, file, N words),
// FsCmdArcN takes (arc, N words). Pointer arguments are passed as words.
typedef s32 (*FsCmdArc0)(FSArchive *arc);
typedef s32 (*FsCmdArc1)(FSArchive *arc, u32 a);
typedef s32 (*FsCmdArc2)(FSArchive *arc, u32 a, u32 b);
typedef s32 (*FsCmdArc3)(FSArchive *arc, u32 a, u32 b, u32 c);
typedef s32 (*FsCmdArc4)(FSArchive *arc, u32 a, u32 b, u32 c, u32 d);
typedef s32 (*FsCmdFile0)(FSArchive *arc, FSFile *file);
typedef s32 (*FsCmdFile1)(FSArchive *arc, FSFile *file, u32 a);
typedef s32 (*FsCmdFile2)(FSArchive *arc, FSFile *file, u32 a, u32 b);
typedef s32 (*FsCmdFile3)(FSArchive *arc, FSFile *file, u32 a, u32 b, u32 c);

// Calls the archive's handler for command with the file's arguments, completes the command and returns its result.
s32 FSi_InvokeArchiveCommand(FSFile *file, u32 command) {
    FSArchive *arc;
    const FSArchiveVtbl *vtbl;
    s32 result;

    arc = file->arc;
    vtbl = arc->vtbl;
    if (command >= 0x23) {
        result = 4;
    } else if (vtbl->command[command] == NULL) {
        result = 4;
    } else {
        switch (command) {
        case 0: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile2)vtbl->command[0])(arc, file, a[0], (u32)&a[1]);
            break;
        }
        case 1: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile2)vtbl->command[1])(arc, file, a[0], (u32)&a[1]);
            break;
        }
        case 2: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile2)vtbl->command[2])(arc, file, a[0], a[1]);
            break;
        }
        case 3: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile1)vtbl->command[3])(arc, file, a[0]);
            break;
        }
        case 4: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc4)vtbl->command[4])(arc, a[0], a[1], (u32)&a[2], a[3]);
            break;
        }
        case 5: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile3)vtbl->command[5])(arc, file, a[0], a[1], (u32)&a[2]);
            break;
        }
        case 6: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile2)vtbl->command[6])(arc, file, a[0], a[1]);
            break;
        }
        case 7: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile3)vtbl->command[7])(arc, file, a[1], a[2], (u32)a);
            break;
        }
        case 8:
            result = ((FsCmdFile0)vtbl->command[8])(arc, file);
            break;
        case 9:
            ((FsCmdArc0)vtbl->command[9])(arc);
            return 0;
        case 10:
            ((FsCmdArc0)vtbl->command[10])(arc);
            return 0;
        case 11:
            ((FsCmdArc0)vtbl->command[11])(arc);
            return 0;
        case 12:
            ((FsCmdArc0)vtbl->command[12])(arc);
            return 0;
        case 13: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile3)vtbl->command[13])(arc, file, a[0], a[1], a[2]);
            break;
        }
        case 14: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile2)vtbl->command[14])(arc, file, (u32)a, a[1]);
            break;
        }
        case 15: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile1)vtbl->command[15])(arc, file, (u32)a);
            break;
        }
        case 16: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile1)vtbl->command[16])(arc, file, (u32)a);
            break;
        }
        case 17:
            ((FsCmdArc0)vtbl->command[17])(arc);
            return 0;
        case 18:
            ((FsCmdArc0)vtbl->command[18])(arc);
            return 0;
        case 19: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc1)vtbl->command[19])(arc, (u32)a);
            break;
        }
        case 20: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc3)vtbl->command[20])(arc, a[0], a[1], a[2]);
            break;
        }
        case 21: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc2)vtbl->command[21])(arc, a[0], a[1]);
            break;
        }
        case 22: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc4)vtbl->command[22])(arc, a[0], a[1], a[2], a[3]);
            break;
        }
        case 23: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc3)vtbl->command[23])(arc, a[0], a[1], a[2]);
            break;
        }
        case 24: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc3)vtbl->command[24])(arc, a[0], a[1], a[2]);
            break;
        }
        case 25: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc3)vtbl->command[25])(arc, a[0], a[1], a[2]);
            break;
        }
        case 26: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc2)vtbl->command[26])(arc, a[0], a[1]);
            break;
        }
        case 27: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc4)vtbl->command[27])(arc, a[0], a[1], a[2], a[3]);
            break;
        }
        case 28: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdArc1)vtbl->command[28])(arc, a[0]);
            break;
        }
        case 30:
            result = ((FsCmdFile0)vtbl->command[30])(arc, file);
            break;
        case 31: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile1)vtbl->command[31])(arc, file, a[0]);
            break;
        }
        case 32: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile3)vtbl->command[32])(arc, file, a[0], a[1], a[2]);
            break;
        }
        case 33:
            result = ((FsCmdFile0)vtbl->command[33])(arc, file);
            break;
        case 34: {
            u32 *a = (u32 *)file->argument;
            result = ((FsCmdFile2)vtbl->command[34])(arc, file, a[0], a[1]);
            break;
        }
        default:
            result = 4;
            break;
        }
    }
    if (FSi_IsEventCommand(command) == 0) {
        if ((file->stat & FS_FILE_STAT_BLOCKING) != 0) {
            result = FSi_WaitForArchiveCompletion(file, result);
        } else if (result != 0x100) {
            FSi_EndCommand(file, result);
        }
    }
    return result;
}
