// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEListBox.h"
#include "FEngInterpolation.h"
#include <math.h>

void FEListBox::Update(float dt) {
    blink += blinkRate * dt;
    if (blink < 0.0f) {
        blink = 0.0f;
        blinkRate = -blinkRate;
    } else if (!(blink <= 1.0f)) {
        blink = 1.0f;
        blinkRate = -blinkRate;
    }
    if (listFlags & 2) {
        FEVector2 direction(*(FEVector2 *)&unknown_98);
        FEVector2 &size = *(FEVector2 *)&unknown_7c;
        FEVector2 &scroll = *(FEVector2 *)&scrollX;
        FEVector2 &target = *(FEVector2 *)&targetX;
        FEVector2 step(direction);
        step *= (float)fabs(direction.Dot(size)) * dt;
        scroll += step;
        if (!(direction.Dot(target) - direction.Dot(scroll) >= 0.0f)) CompleteScroll();
    }
}
