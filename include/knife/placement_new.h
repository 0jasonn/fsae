#ifndef KNIFE_PLACEMENT_NEW_H
#define KNIFE_PLACEMENT_NEW_H

// Placement form of operator new: constructs an object in storage that exists already, without a test for NULL.
#pragma use_simple_stdpnew on
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

#endif
