#ifndef GAME_FADER_H
#define GAME_FADER_H

// Class and method names come from the symbol table. Member names are inferred from use.
#include "Color.h"

struct FaderPrimitive;

class CFader {
public:
    CFader();
    static void Init();
    static void Update(float elapsed);
    static bool IsFading();
    static void FadeIn(CColor color, float duration);
    static void FadeOut(CColor color, float duration);
    static void Flash(CColor color, float start, float duration);

    FaderPrimitive *primitive;

    static CColor BLACK, WHITE, GREY;
};
#endif
