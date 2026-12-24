#include "ui/lobby.h"
#include "ui/widget/uiobject.h"
#include "engine/screen_globals.h"
#define LOBBY (data_02181860.lobby)
#define OBJECTS ((UIObject *)LOBBY->objects)
void displink(s32 value) {
    UIPos2 pos = data_020ded8c;
    u8 index = value + 0x17;
    OBJECTS[index].durationFP = 0;
    OBJECTS[index].pos.x = (u32)pos.x << 12;
    OBJECTS[index].pos.y = (u32)pos.y << 12;
    OBJECTS[index].active = 0;
    addOamUiObj((GXOamAttr *)(*(u8 **)(((u8 *)&data_0217d23c) + 0x10c) + 0x3e0), 0x10, (UIObject *)(&OBJECTS[index]));
}
