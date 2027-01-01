#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/obj_delete_api.h"

// Destructors of the runtime type information classes: std::type_info (0x0200c8c4), __cxxabiv1::__class_type_info
// (0x0200c8c8 to 0x0200c8f8) and __cxxabiv1::__si_class_type_info (0x0200c90c and 0x0200c920). Their vtables
// (_ZTVN10__cxxabiv120__si_class_type_infoE at 0x020dfad8 and _ZTVN10__cxxabiv117__class_type_infoE at 0x020dfae8)
// point here.

// Empty: destructor of std::type_info.
void TypeInfo_dtorBase(void) {
}

// Destructor of __class_type_info: runs the empty base destructor and returns value.
int ClassTypeInfo_dtor(int value) {
    TypeInfo_dtorBase();
    return value;
}

// ClassTypeInfo_dtorDelete(self) (0x0200c8dc): runs the empty stub, deletes self and returns it.
void *ClassTypeInfo_dtorDelete(void *self) {
    TypeInfo_dtorBase();
    operator delete(self);
    return self;
}

// Base class destructor of __class_type_info: runs the empty type_info destructor and returns value.
int ClassTypeInfo_dtorBase(int value) {
    TypeInfo_dtorBase();
    return value;
}

// Destructor of __si_class_type_info: runs ClassTypeInfo_dtorBase and returns value.
int SiClassTypeInfo_dtor(int value) {
    ClassTypeInfo_dtorBase(value);
    return value;
}

// SiClassTypeInfo_dtorDelete(self) (0x0200c920): passes self through the stub at 0x0200c8f8, deletes it and returns it.
void *SiClassTypeInfo_dtorDelete(void *self) {
    ClassTypeInfo_dtorBase((int)self);
    operator delete(self);
    return self;
}
