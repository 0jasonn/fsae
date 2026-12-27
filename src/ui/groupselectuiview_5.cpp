#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "ui/widget/uiobject.h"
#include "ui/groupselectuiview.h"
#include "ui/fileselui.h"

// Functions in this file (original names from the debug build):
//   groupSelectUIView::viewDidDisapper (0x020b11a0)

// groupSelectUIView::viewDidDisapper (0x020b11a0): leaves the text renderer and the title dialog, and clears the
// text buffer of the view
void groupSelectUIView::viewDidDisapper(void) {
    Knife_Message_CleanupTextRenderer();
    knife_title_dialogDelete();
    subTaskSendObjChar(fileSelCtrl.objInfo.charChunk->pRawData, 0, 0x2000);
}
