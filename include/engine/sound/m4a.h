#ifndef ENGINE_SOUND_M4A_H
#define ENGINE_SOUND_M4A_H

#include "types.h"
#include "knife/app/knife_file_2.h"
#include "knife/comm/datalink.h"
#include "knife/sound/knife_sound.h"
#include "engine/gz_memory.h"

// The sound globals are m4aSoundWork (Knife::File::FileTable, knife_file_2.h), defined in src/engine/sound/m4a.cpp.

extern "C" {
// Calls from the m4a code into other units (dsd names where the function has none yet)
void Knife_File_Entity_sync(Knife::File::Entity *self);
u32 Knife_File_Entity_getField58(Knife::File::Entity *self);
BOOL Knife_Sound_Heap_initialize(void *heap, void *memory, u32 size);
BOOL Knife_Sound_MemoryArchive_initialize(void *archive, void *data);
void Knife_Sound_DataManager_loadGroup(void *manager, s32 group, void *heap);
void Knife_Sound_System_update(void);
void Knife_Sound_System_initialize(void);
void Knife_Sound_System_fwd_08c630(void);
void Knife_Sound_Handle_stop(void *handle, s32 a, s32 b);
void Knife_Sound_Handle_volume(void *handle, s32 a, s32 b);
void Knife_Sound_SequenceHandle_fwdPlayer_08c4a0(void *handle, s32 value);
s32 Knife_Sound_SequenceHandle_getPlayerNumber(void *handle);
KnifeSoundWaveHandle *Knife_Sound_System_getWaveHandle(s32 index);
void *Knife_Sound_System_findHandle(u32 id);
void knifeSoundSetWordReturnOne(void *manager, void *archive, s32 a, s32 b);
void *Knife_Sound_ArchivePlayer_startSequenceArchive(void *self, s32 a, s32 b, s32 c, s32 d, s32 e);
void SndTable_SetWord4(s32 index, u16 value);
s32 Menu_GetSlotWord(s32 a);
void SndVoicePool_SetPaused(s32 a, s32 b);
BOOL m4aLoadingCheck(s32 group);
void m4aSongNumStart(u16 songNum);
u32 m4aSongNumIsPlaying(u16 songNum);
void m4aSongNumContinue(u16 songNum, u32 arg);
void m4aSongNumLoadAndStart(u32 songNum);
u32 knifeSoundGetFlag0e(void *handle);
u16 MPlayGetVolume(u16 songNum);
void m4aSongNumSetParam(u16 songNum, u16 unused, s32 param);
void m4aMPlayAllStop(void);
void m4aEnterManual(void);
void Knife_Sound_System_pause(s32 pause);
void SndTable_SetByte8(s32 a, s32 b);
void SndMaster_SetPan(s32 a);
s32 GzFile_open(void *file, const char *path);
u32 GzFile_getLength(void *file);
u32 GzFile_read(void *file, void *dst, u32 size);
void GzFile_close(void *file);
void m4aReleaseWaveData(s32 index, s32 which);
extern char m4aSoundTableFilePath[]; // name of the file the sound init opens first
extern char m4aSoundArchiveFilePath[]; // name of the file the sound init opens second
extern char knifeApp_messageFilePath[];
void KnifeApp_loadField20(void *self);
void KnifeApp_TextTokenizer_initWithData(void *self, void *data, u32 size);
void m4aSoundInit(void);
void Knife_Message_TextTokenizer_finalize(void *self);
void TextBox_SetDefaultHandler(void *obj, void *buffer);
void Knife_Message_TextTokenizer_initialize(void *self, const void *data, u32 size, void *pool, u32 poolSize);
void *loadFile(u32 *size, const char *path, s32 align);
u8 *KnifeApp_getZeldaResource_08ddcc(void *a, s32 id);
}

// Calls and data of the KnifeApp singleton code
extern "C" {
void Knife_Comm_WirelessIcon_WirelessIcon(void *self);
void Knife_Hud_HudManager_ctor(void *self);
void Knife_Message_TextTokenizer_ctor_08e3b4(void *self);
void Chain_Push(void *obj, void *dtor, void *handle);
extern u32 knifeApp_instanceInitFlags;
extern u8 knifeApp_instance[];
extern u8 knifeApp_instanceWirelessIcon[];
extern u8 knifeApp_instanceDtorNode[];
extern u8 knifeApp_instanceTextTokenizer[];
extern char Knife_Message_MessageTextRender_vtable[];
extern char Knife_Message_TextRender_vtable[];
void m4aSoundResume(void);
void m4aSongNumSetPlayerValue(u16 songNum, s32 value);
void m4aSongNumSetVolume(u16 songNum, u16 volume);
void m4aSongNumStartOrContinue(u16 songNum);
void m4aSongNumStop(u16 songNum);
void pauseWavePlayer(s32 pause);
}

// C++ (mangled) functions called by the m4a code
void Menu_SetMasterVolume(long volume);

void m4aSoundMain(void); // 0x0208d004

#endif
