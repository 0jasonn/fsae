#include "engine/functions.h"
#include "ui/widget/ctrl_scroll.h"

// ManualTocPanel_animate(self) (0x020bacb8, provisional name): per-frame animation of a table of contents. Panel A slides in or out
// (y moves by 0x20 towards 0x96 while opening is clear, towards 0 while it is set), panel B follows it mirrored, the side
// pane eases towards sideTargetX (by at most 0x20 a frame) and drags the list pane with it, the vertical offset eases
// towards its target, and the cursor/side pane get the selected flag when the list slider has settled. Finally the four
// countdown lists tick.
void ManualTocPanel_animate(ManualTocPanel *self) {
    CtrlPos16 posOpen;
    CtrlPos16 posClose;
    CtrlPos16 posB;
    CtrlPos16 posSide;
    CtrlPos16 posList;
    UIElement *panelA = &self->openPanel;
    UIElement *panelB = &self->closedPanel;
    s16 mainCoord;
    s16 auxCoord;
    s32 dir;
    s16 step;
    s32 diff;
    s32 flag;

    auxCoord = panelA->offsetX;
    mainCoord = panelA->offsetY;
    if (self->isListOpen) {
        if (mainCoord > 0) {
            diff = mainCoord - 0x20;
            if (diff < 0) {
                diff = 0;
            }
            mainCoord = (s16)diff;
            posOpen.x = auxCoord;
            posOpen.y = mainCoord;
            panelA->setOffset(&posOpen);
        }
    } else if (mainCoord < 0x96) {
        mainCoord = (s16)(mainCoord + 0x20);
        if (mainCoord > 0x96) {
            mainCoord = 0x96;
        }
        posClose.x = auxCoord;
        posClose.y = mainCoord;
        panelA->setOffset(&posClose);
    }
    posB.x = panelB->offsetX;
    posB.y = 0xec - mainCoord;
    panelB->setOffset(&posB);

    mainCoord = self->subPages->offsetX;
    s16 sideY = self->subPages->offsetY;
    if (mainCoord != self->sideTargetX) {
        dir = mainCoord > self->sideTargetX;
        diff = self->sideTargetX - mainCoord;
        if (diff < 0) {
            diff = -diff;
        }
        step = diff;
        if (step > 0x20) {
            step = 0x20;
        }
        if (dir) {
            step = -step;
        }
        mainCoord += step;
        posSide.y = sideY;
        posSide.x = mainCoord;
        self->subPages->setOffset(&posSide);
        diff = mainCoord - 0x89;
        posList.y = self->chapters->offsetY;
        if (diff > 0) {
            diff = 0;
        }
        posList.x = diff;
        self->chapters->setOffset(&posList);
        if (mainCoord == self->sideTargetX) {
            ManualTocPanel_updateOffsetTarget(self);
        }
    }
    if (self->offsetTarget != self->bgOffset[0].x) {
        dir = self->bgOffset[0].x > self->offsetTarget;
        diff = self->offsetTarget - self->bgOffset[0].x;
        if (diff < 0) {
            diff = -diff;
        }
        step = diff;
        if (step > 0x20) {
            step = 0x20;
        }
        if (dir) {
            step = -step;
        }
        self->bgOffset[0].x += step;
    }
    if (ItemsPanel_stepScroll(self->chapters, ManualTocPanel_getChapterRow, self->itemList) && self->hasSubPages) {
        flag = 1;
        if (self->chapters->scrollY != self->chapters->scrollTargetY) {
            flag = 0;
        }
        self->cursor->setEnabled(flag);
        self->subPages->setEnabled(flag);
    }
    ObjButton_countDown(self->closeButton);
    ObjButton_countDown(self->listButton);
    ObjButton_countDown(self->prevButton);
    ObjButton_countDown(self->nextButton);
}
