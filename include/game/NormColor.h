#ifndef GAME_NORM_COLOR_H
#define GAME_NORM_COLOR_H
// A colour with float channels. The class name comes from the symbols; channel names are descriptive.
class CNormColor {
  public:
    float r, g, b, a;
    CNormColor() : r(0.0f), g(0.0f), b(0.0f), a(1.0f) {}
    CNormColor(float ar, float ag, float ab, float aa) : r(ar), g(ag), b(ab), a(aa) {}
};

class CColor;
// The scale and offset that the renderer applies to every colour, registered as EAGL shader variables.
namespace GlobalColorModifier {
void Init();
void SetScale(const CNormColor &);
void SetScale(const CColor &);
void SetOffset(const CNormColor &);
void SetOffset(const CColor &); // Not in the finished game: see draw_context.cpp.
void SetDefaults();
} // namespace GlobalColorModifier
#endif
