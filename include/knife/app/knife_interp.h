#ifndef KNIFE_APP_KNIFE_INTERP_H
#define KNIFE_APP_KNIFE_INTERP_H

#include "types.h"
#include "sdk/fx/fx.h"

inline s32 clampValue(s32 value, s32 low, s32 high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

inline s32 addClamp(const s32 &time, const s32 &step) {
    return clampValue(time + step, 0, 0x1000);
}

namespace Knife {

// Interpolation of a value from a to b over the time 0 to 0x1000 (1.0). Without a function the value is b once the time
// is 1.0 and a before that. Interp<VecFx32> has 0x30 bytes.
template <class T> class Interp {
public:
    typedef T (*Function)(const T &a, const T &b, s32 t);

    Interp() : t(0), fn(NULL) {
    }
    virtual ~Interp() {
    }

    // Sets the function and both ends, rewinds the time and computes the first value
    void start(Function function, const T &from, const T &to) {
        fn = function;
        a = from;
        b = to;
        t = 0;
        update();
    }

    // Sets both ends and the time and computes the value with the function that is already set
    void set(const T &from, const T &to, s32 time) {
        a = from;
        b = to;
        t = time;
        update();
    }

    // Sets the time, clamped to 0..0x1000, and computes the value
    void setTime(s32 time) {
        t = clampValue(time, 0, 0x1000);
        update();
    }

    // Advances the time by step (clamped to 0x1000) and computes the value; nothing happens once the time is 0x1000
    void step(const s32 &step) {
        if (t < 0x1000) {
            t = addClamp(t, step);
            update();
        }
    }

    void update() {
        if (fn != NULL) {
            value = fn(a, b, t);
        } else if (t >= 0x1000) {
            value = b;
        } else {
            value = a;
        }
    }

    T a;         // 0x04: start
    T b;         // 0x10: end
    T value;     // 0x1c: current value
    s32 t;       // 0x28: time
    Function fn; // 0x2c
};

// The curves (knife_interp.cpp)
s32 Interp_Fx32_Decel(const s32 &a, const s32 &b, s32 t);                 // ease-out of a single 20.12 value
VecFx32 Interp_VecFx32_None(const VecFx32 &a, const VecFx32 &b, s32 t);   // a before t = 1.0, then b
VecFx32 Interp_VecFx32_Linear(const VecFx32 &a, const VecFx32 &b, s32 t);
VecFx32 Interp_VecFx32_Decel(const VecFx32 &a, const VecFx32 &b, s32 t);  // ease-out

}

#endif
