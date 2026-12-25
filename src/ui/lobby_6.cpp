#include "engine/functions.h"
#include "ui/widget/uiobject.h"
#include "ui/view_motion.h"
#include "knife/comm/wireless_manager.h"
#include "game/eff.h"
#include "game/bg_info.h"
#include "knife/subtask/subtask_init.h"
#include "ui/setuptext.h"
#include "knife/message/gamestart.h"
#include "knife/app/knife_app.h"
#include "engine/radar_init.h"
#include "engine/com_work.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "ui/lobby.h"
#include "engine/screen_globals.h"

// Functions in this file (original names from the debug build):
//   subTask_lobby_init (0x020b1378), subTask_lobby_end (0x020b1920)

#define LOBBY (data_02181860.lobby)
#define LOBBY_OBJECTS ((UIObject *)LOBBY->objects)

// subTask_lobby_init() (0x020b1378): sets up the lobby screen: clears and allocates the lobby block, initialises the
// 0x20 UI objects, loads the backgrounds and cell animations and places the objects at their start positions
void subTask_lobby_init(void) {
    u32 i;
    u32 j;
    s32 zero;
    s32 slotCount;
    UIObject *object;
    u8 *source;
    s32 k;
    s32 language;
    u32 scrIndex;

    SubtaskStatusWork **work = (SubtaskStatusWork **)&data_0217d348;
    (*work)->indicatorCountdown = 0;
    (*work)->indicatorCountdownAlt = 0;
    i = 0;
    data_02181860.lobby = (LobbyState *)data_021818a8;
    MI_CpuFill(data_021818a8, 0, 0xbc);
    zero = 0;
    LOBBY->phase = i;
    LOBBY->objectCount = 0x20;
    LOBBY->objects = (u8 *)func_0208e148((s8)LOBBY->objectCount * 0x58);
    LOBBY->unk_b0 = EL_GetGlobalAdr(0x600, 0x20);
    LOBBY->unk_b4 = EL_GetGlobalAdr(0x600, 0x20);
    LOBBY->unk_b8 = EL_GetGlobalAdr(0x5000, 0x20);
    MIi_CpuClearFast(0, pauseDialogBuffer, 0x600);
    func_020a1a1c(pauseDialogWindow);
    for (i = 0; i < 4; i++) {
        LOBBY->palette[i] = 3;
    }
    for (j = 0; j < (s8)LOBBY->objectCount; j++) {
        UIObject_init((UIObject *)(LOBBY->objects + j * 0x58), (u8)j);
    }
    subTask_lobby_init_vram();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        *(s32 *)(data_0217c23c + 0xf64) = zero;
        data_02126a34 = 4;
    } else {
        *(s32 *)(data_0217c23c + 0xf64) = 2;
        LOBBY->phase = 1;
        LOBBY->panelMode[1] = 1;
        LOBBY->panelMode[2] = 2;
        LOBBY->panelMode[3] = 2;
        data_02126a34 = 6;
    }
    *(s32 *)(data_0217c23c + 0xf6c) = zero;
    *(s32 *)(data_0217c23c + 0xf70) = zero;
    *(s32 *)(data_0217c23c + 0xf4c) = 0x40;
    subTask_init_bg2(0x12, 0x13, -1);
    scrIndex = KnifeApp_isWirelessMode(KnifeApp_getInstance()) ? 0x14 : 0x2e;
    subTask_init_bg2_lang(0, 0x2000);
    initScrWithLoad((BGInfo *)data_0217a2f8, 2, scrIndex);
    initScrWithLoad((BGInfo *)data_0217a2d8, 1, 0x15);
    subTask_init_obj(0x17, 0x1a, 0x1b, 0x1c);
    subTask_init_obj_lang(1, 0x2000);
    {
        LobbyCellTable cells = data_020dedd4;
        initCellAnimation((SubtaskRadarBlock *)((u8 *)data_02181860.lobby + 0x3c), 0x18, 0x19);
        for (slotCount = 0; slotCount < 0x20; slotCount++) {
            object = (UIObject *)(LOBBY->objects + slotCount * 0x58);
            if (cells.entry[slotCount].id < 0) {
                object->unk_02[0] = (u8)(-1 - cells.entry[slotCount].id) + 1;
            } else {
                if (cells.entry[slotCount].id & 0x80) {
                    object->cellResourceId = cells.entry[slotCount].id & 0x7f;
                    source = data_0217a258;
                } else {
                    object->cellResourceId = cells.entry[slotCount].id;
                    source = (u8 *)data_02181860.lobby + 0x3c;
                }
                object->scale = cells.entry[slotCount].scale;
                object->cellPlayer = (u8 *)subTask_GetNewCellAnimation(&object->cellIndex);
                ResPlayer_Start(object->cellPlayer, ResTable_GetEntry(*(u8 **)(source + 0x24), object->cellResourceId),
                                *(u8 **)(source + 0x1c));
            }
        }
    }
    for (k = 0; k < 4; k++) {
        subtask_setFlag(k, (s8)k);
        *(s32 *)((u8 *)&data_0217a23c + k * 0x18 + 0x2eb0) = 0x2c000;
    }
    i = 0;
    LOBBY_OBJECTS[29].durationFP = i;
    LOBBY_OBJECTS[29].pos.x = i - 0x100000;
    LOBBY_OBJECTS[29].pos.y = i;
    LOBBY_OBJECTS[30].durationFP = i;
    LOBBY_OBJECTS[30].pos.x = i - 0x100000;
    LOBBY_OBJECTS[30].pos.y = i;
    for (u32 n = 0; n < 3; n++) {
        data_0217a23c.panelPos[n].x = LOBBY_OBJECTS[28 + n].pos.x >> 12;
        data_0217a23c.panelPos[n].y = LOBBY_OBJECTS[28 + n].pos.y >> 12;
    }
    language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    *(u8 **)((u8 *)data_0211c168 + 0x38) = *(u8 **)((u8 *)&data_0217a23c + 0xb0) + 0xc;
    Knife::Message::SetupTextRenderer((const Knife::Message::TextRenderSceneInfo *)data_0211c168,
                                      (Knife::Message::Language)language, 0);
    Knife_Message_setPendingPtr(0xde);
    {
        u8 *app = (u8 *)KnifeApp_getInstance();
        *(s32 *)(app + 0x10) = 0;
        *(s32 *)(app + 0x14) = 0;
    }
    *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1f00;
    comWork.send.stageFlag = 0;
    LOBBY_OBJECTS[0].durationFP = 0;
    LOBBY_OBJECTS[0].pos.x = 0x100000;
    LOBBY_OBJECTS[0].pos.y = data_020de834 << 12;
    LOBBY_OBJECTS[1].durationFP = 0;
    LOBBY_OBJECTS[1].pos.x = 0x100000;
    LOBBY_OBJECTS[1].pos.y = data_020de834 << 12;
    LOBBY_OBJECTS[4].durationFP = 0;
    LOBBY_OBJECTS[4].pos.x = 0x18000;
    LOBBY_OBJECTS[4].pos.y = (data_020de840 + 0xb4) << 12;
    LOBBY_OBJECTS[3].durationFP = 0;
    LOBBY_OBJECTS[3].pos.x = 0x100000;
    LOBBY_OBJECTS[3].pos.y = (data_020de840 + 0xc0) << 12;
    LOBBY_OBJECTS[2].durationFP = 0;
    LOBBY_OBJECTS[2].pos.x = 0x100000;
    LOBBY_OBJECTS[2].pos.y = (data_020de840 + 0xc0) << 12;
    LOBBY_OBJECTS[5].durationFP = 0;
    LOBBY_OBJECTS[5].pos.x = 0x80000;
    LOBBY_OBJECTS[5].pos.y = 0x60000;
    object = &LOBBY_OBJECTS[5];
    object->unk_02[2] = 1;
    object->frameCounter = 0;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        if (((const Knife::Comm::WirelessManager *)func_020909c8())->getState() == 8) {
            LOBBY->unk_a4 = 1;
        }
    }
    subTaskSendStopScr(1);
    subTaskSendStopScr(2);
    subtask_draw_status_clear();
}

// subTask_lobby_end() (0x020b1920): ends the lobby subtask. Deletes the title dialog, frees the four lobby blocks and
// the object info blocks, stops the room and the fade, and clears the wireless flag of the exchange state when the
// device is in wireless mode
void subTask_lobby_end(void) {
    u32 slot;

    knife_title_dialogDelete();
    func_0208e188((data_02181860.lobby)->objects);
    func_0208e188((data_02181860.lobby)->unk_b0);
    func_0208e188((data_02181860.lobby)->unk_b4);
    func_0208e188((data_02181860.lobby)->unk_b8);
    for (slot = 0; slot < 4; slot++) {
        subTask_free_slot(slot);
    }
    subTask_free_objinfo((OBJInfo *)data_0217a258);
    subTask_free_objinfo((OBJInfo *)(*(u8 **)(((u8 *)&data_02181860) + 4) + 0x3c));
    func_0209bee4();
    Knife_Message_CleanupTextRenderer();
    if ((data_02181860.lobby)->phase != 8 && (data_02181860.lobby)->phase != 7) {
        eff_fade_out_init(0x1000);
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        comWork.holdFlag = 0;
    }
}
