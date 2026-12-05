#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set22.h"

// setinfo, 0x02066020: reads one script command at p and executes it, returns the next script position.
// Opcodes 0xa to 0xd set the frame
// timer, the type bits, the area mask or the wait timer; 0xe jumps back; 0xf removes the entity. Other opcodes spawn a
// child entity at the cell given by the command.
u16 *setinfo(Entity *e, u16 *script) {
    Entity *child;
    u16 *cursor;
    u16 command;
    u8 opcode;

    cursor = script;
    command = *cursor;
    opcode = (command >> 12) & 0xff;
    if (opcode == 0xe) {
        cursor = (u16 *)((u8 *)cursor - (((u32)command << 20) >> 19));
        command = *cursor;
        opcode = (command >> 12) & 0xff;
    }
    switch (opcode) {
    default:
        child = GetEnemyWork(10);
        if (child == 0) {
            break;
        }
        ObjPosCopy(e, child);
        child->x.HALF.HI = data_0213492c[e->areaIndex * 2] + ((((u32)*cursor << 26) >> 22) + 8);
        child->y.HALF.HI = (((*cursor & 0xfc0) >> 2) + 8) + em12_spawnOffsetY[e->areaIndex * 2];
        child->type = opcode;
        break;
    case 0xa:
        VARS(Vars_Set22, e)->frameTimer = (command & 0xfff) * 30;
        break;
    case 0xb:
        VARS(Vars_Set22, e)->typeBits = ParseTypeBits(command & 0xff);
        e->action++;
        break;
    case 0xc:
        em12_typeMasks[e->areaIndex] |= flagBits[command & 0x1f];
        break;
    case 0xd:
        VARS(Vars_Set22, e)->waitTimer = (command & 0xfff) * 60;
        e->action++;
        break;
    case 0xf:
        PutObjWork(e);
        return 0;
    }
    return cursor + 1;
}
