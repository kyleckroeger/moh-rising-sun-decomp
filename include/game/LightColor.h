// AI-assisted reconstruction from GR8E69; see docs/LightVolumes.md. Apart from Light.h, because light.cpp emits every
// inline of that header's classes but none of this one's.
#ifndef GAME_LIGHT_COLOR_H
#define GAME_LIGHT_COLOR_H
// Four floats: 0-255 color components and a fourth word. Assignment copies the
// four floats individually, as CPropertyAnimLight::BeginUpdate's copy shows. The
// type and member names are descriptive.
class LightColor {
  public:
    float r, g, b, a;
    LightColor() {}
    LightColor(float ar, float ag, float ab, float aa) {
        r = ar;
        g = ag;
        b = ab;
        a = aa;
    }
    void SetBlack() {
        r = 0.0f;
        g = 0.0f;
        b = 0.0f;
        a = 1.0f;
    }
    LightColor &operator=(const LightColor &o) {
        r = o.r;
        g = o.g;
        b = o.b;
        a = o.a;
        return *this;
    }
};
#endif
