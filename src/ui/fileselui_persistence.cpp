#include "engine/functions.h"
#include "ui/fileselui_view.h"

void fileSelUIView_serialize(FileSelUIView *self, u8 **buf) {
    self->baseView->serialize(buf);
    self->modeSelView->serialize(buf);
    self->nameEntryView->serialize(buf);

    MI_CpuCopy(&self->cursor, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->state, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->isListHidden, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->needsRedraw, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->savedStateCount, *buf, 4);
    *buf += 4;
    MI_CpuCopy(self->savedStates, *buf, 0x20);
    *buf += 0x20;
}

void fileSelUIView_deserialize(FileSelUIView *self, u8 **buf) {
    self->baseView->deserialize(buf);
    self->modeSelView->deserialize(buf);
    self->nameEntryView->deserialize(buf);

    MI_CpuCopy(*buf, &self->cursor, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->state, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->isListHidden, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->needsRedraw, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->savedStateCount, 4);
    *buf += 4;
    MI_CpuCopy(*buf, self->savedStates, 0x20);
    *buf += 0x20;
}
