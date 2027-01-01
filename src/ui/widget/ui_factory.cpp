#include "engine/functions.h"
#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

// Create helpers of the UI objects of the manual viewer (scroll button, panel, element with a rectangle, items
// panel). Each one allocates its record from the allocator in the first word of holder, returns NULL when the
// allocation fails and otherwise returns the object initialised in place.

// Creates a ScrollButton.
void *ScrollButton_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, sizeof(ScrollButton));
    if (obj != NULL) {
        return new (obj) ScrollButton();
    }
    return NULL;
}

// Creates a UIPanel.
void *UIPanel_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, sizeof(UIPanel));
    if (obj != NULL) {
        return new (obj) UIPanel();
    }
    return NULL;
}

// Creates a UIElement with the given position and size.
void *UIElement_createWithRect(void *holder, Point *position, Point *size) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, sizeof(UIElement));
    if (obj != NULL) {
        return new (obj) UIElement(*position, *size);
    }
    return NULL;
}

// Creates an ItemsPanel.
void *ItemsPanel_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, sizeof(ItemsPanel));
    if (obj != NULL) {
        return new (obj) ItemsPanel();
    }
    return NULL;
}
