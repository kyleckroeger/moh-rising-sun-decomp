// AI-assisted GR8E69 layout inferred from compartment.cpp. See docs/Rendering.md.
#ifndef GAME_LIGHT_CACHE_H
#define GAME_LIGHT_CACHE_H
class CNormColor;
class CVector3;

class CLightCache {
  public:
    struct Vector {
        float x, y, z, w;
        Vector() {}
        Vector(const Vector &o) : x(o.x), y(o.y), z(o.z), w(o.w) {}
        Vector &operator=(const Vector &o) {
            x = o.x;
            y = o.y;
            z = o.z;
            w = o.w;
            return *this;
        }
    };
    struct Entry {
        Vector color, position;
        Entry operator=(const Entry &o) {
            color = o.color;
            position = o.position;
            return *this;
        }
    };
    struct CLightBlock {
        Entry lights[16];
        int count;
        unsigned int unknown204[3];
        CLightBlock() { Reset(); }
        void Reset();
        void AddLight(const CNormColor &, const CVector3 &, float);
        int GetNumLights();
    };
    struct Slot {
        CLightBlock block;
        int index;
        unsigned int unknown214[3];
    };
    static int ms_iCurrSlot, ms_iLastSlot, ms_iCurrFrame;
    static Slot ms_slots[4];
    static CLightBlock ms_CompartmentLights;
};

#endif
