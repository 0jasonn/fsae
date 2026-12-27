#ifndef UI_STAGESEL_H
#define UI_STAGESEL_H

// Declarations used by the stage select files (src/wip/C/stagesel*.cpp) that are not in engine/functions.h yet

#include "types.h"
#include "knife/comm/msgscrn.h"
#include "knife/message/selectiondialog.h"

extern "C" {
void stagesel_omoide(void); // 0x02079dcc, stage select handler (sselStateHandlers)
void stagesel_syuren(void); // 0x0207a3e4, stage select handler (sselStateHandlers)
}

void stagesel_loadsel(u16 index, int mode);
void stagesel_dialogDisp(u8 index, u32 unused);
void stagesel_dialogDelete(void);
void ssel_pause_dialogDisp(u32 index, s32 unused, u8 value);
int ssel_pause_dialogUpdate(void);
void effect_char_load(u8 index, int mode);
void set_please_wait(void);
void del_please_wait(void);
void start_select(int mode);
void stagesel_scroll(void);
int stagesel_save(u8 mode);
int stagesel_save_tutorial(void);
void stagesel_save_tutorial_update(void);
void stagesel_move(void);
extern u32 data_02134900; // pending message flag, cleared once the message is requested (set41_move)
void ComRequest(u8 request);

// Source and size of the graphics of a stage select character
typedef struct SselCharDma {
    void *src;
    u32 size;
} SselCharDma;

// Data of the stage select dialogs (sselDialogParams). The parts are also reached through their own symbols.
typedef struct SselDialogParams {
    /* 00 */ u8 stageNos[0x34];         // stage of each cursor position
    /* 34 */ KnifeMsgScrn msgScrn;      // sselDialogMsgScrn
    /* 6c */ KnifeMsgScrn pauseMsgScrn; // sselPauseMsgScrn
    /* a4 */ SselCharDma charDma[6];    // sselCharDmaList; the sources are set by the first effect_char_load
} SselDialogParams;
extern SselDialogParams sselDialogParams;

// One 6-byte row of the stage select dialog table: layout key, message index and sound effect
typedef struct SselDialogRow {
    u16 layout;
    u16 msgIndex;
    u16 sfxId;
} SselDialogRow;

extern KnifeSelectDialog sselPauseDialog; // selection dialog of the stage select pause

#endif
