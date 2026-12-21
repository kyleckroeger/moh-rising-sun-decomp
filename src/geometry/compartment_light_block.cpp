// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "LightCache.h"
#include "CVector3.h"
class CNormColor {
  public:
    float r, g, b, a;
};
// Defined in the same original compartment.cpp local symbol scope.
float Clamp0to255(const float &);

void CLightCache::CLightBlock::Reset() {
    count = 0;
}

void CLightCache::CLightBlock::AddLight(const CNormColor &color, const CVector3 &pos, float radius) {
    if (count < 16) {
        int slot = count;
        Entry *entries = lights;

        float red = Clamp0to255(color.r);
        float green = Clamp0to255(color.g);
        float blue = Clamp0to255(color.b);
        entries[slot].color.x = red;
        entries[slot].color.y = green;
        entries[slot].color.z = blue;
        entries[slot].color.w = radius;
        entries[count].position.x = pos.x;
        entries[count].position.y = pos.y;
        entries[count].position.z = pos.z;
        entries[count].position.w = 1.0f;
        ++count;
    }
}

int CLightCache::CLightBlock::GetNumLights() {
    return count;
}
