#ifndef GAME_RANKINGSAVE_H
#define GAME_RANKINGSAVE_H

// Implementer D: declarations shared by the D files that functions.h does not have yet (the reviewer moves them).
#include "engine/functions.h"
#include "engine/entity.h"
#include "game/player_flags.h"
#include "engine/player.h"
#include "engine/sound/sound_req.h"

void ComRequest(u8 request);
void ranking_noop(void);
void ranking_scroll(void);
void ranking_calc(void);
void set00itemSet(Entity *e);
void set0a_moveset(Entity *e);
void SetItemAdd(Entity *a, Entity *b);
void YureSet(int a, int b);
void SoundReq(u32 a);
void make_cockpit(void);
void ranking_write_rupee(u16 *cells, u32 value, u8 digits, u16 palette);
void calc_result(void);
void ranking_player_set(void);

// Data used by implementer D's files, typed where the D files need fields.
#include "engine/map_state.h"

#include "engine/display_state.h"

#include "engine/cockpit_state.h"

#include "engine/effect_state.h"

extern const u8 deletedSaveHeader[];
extern const u8 initialSaveHeader[];
extern u8 rankingEntryKeys[];
extern const VoidFunc scrollFuncTable[];
extern const EntityFunc set0b_actions[];
extern const EntityFunc set0c_actions[];
#include "engine/palette_buff.h"
#include "engine/blend_request.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_path.h"
#include "sdk/fs/fs_resource.h"


// Save media (backup) layer, see src/game/backup*.cpp
typedef struct SaveEepInfo {
    /* 00 */ u16 dataSize;
    /* 02 */ u16 headerOffset; // of the 8 byte header (checksum) in the save buffer
    /* 04 */ u16 unk_04;
    /* 06 */ u16 dataOffset;   // of the data in the save buffer
    /* 08 */ u8 unk_08[4];
} SaveEepInfo; // 0x0c bytes, one per slot
extern const SaveEepInfo saveEepInfoTable[];

typedef struct _SAVEHEADER _SAVEHEADER; // FAT header of a save, layout not known yet
s32 checkFatData(_SAVEHEADER *header);
void readFromSaveBuffer(u32 *buffer, u16 index, s32 size);
s32 ReadSaveBufferDword(u16 index, u16 *data);
void ProgramSaveBufferDwordEx(u16 index, u16 *data);
s32 VerifySaveBufferDword(u16 index, u16 *data);
const SaveEepInfo *getEepInfo(u8 slot);
s32 Knife_WriteToMedia(u8 slot, const u32 *data);
s32 ReadFromMedia(u8 slot, u32 *data);
s32 Knife_mediaWrite(void); // returns the FSResult
void writeToSaveBuffer(const void *buffer, u16 value, s32 size);

extern "C" {
}
extern void *saveLoadState;

#endif
