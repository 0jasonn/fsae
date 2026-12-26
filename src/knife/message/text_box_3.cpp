#include "engine/functions.h"
#include "global.h"
#include "knife/message/text_box_api.h"

extern "C" u8 obj_oamShapeTable[];

// TextBox_LookupTable (provisional name): the word in the 16-byte row at obj_oamShapeTable + self[1] * 16, indexed by self[0].
u32 TextBox_LookupTable(u8 *self) {
    u8 *row;

    row = obj_oamShapeTable + self[1] * 16;
    return ((u32 *)row)[self[0]];
}
