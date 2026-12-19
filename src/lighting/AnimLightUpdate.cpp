// AI-assisted reconstruction from GR8E69. See docs/LightVolumes.md.
#include "Light.h"

static inline float Blue(const LightColor &color) { return color.b; }

void CPropertyAnimLight::BeginUpdate(float step) {
    int ticks = (int)step;
    switch (record->field70) {
    case 0:
        frame += ticks;
        if (frame >= record->field72) {
            frame = record->field72 - 1;
            MarkForDestruction(0);
        }
        break;
    case 1:
        frame += ticks;
        while (frame >= record->field72)
            frame -= record->field72;
        break;
    case 2:
        // Mirror the endpoint rules, including the jump from zero back to frame one.
        while (ticks--) {
            if (reverse) {
                if (--frame <= 0) {
                    frame = 1;
                    reverse = 0;
                }
            } else {
                if (++frame >= record->field72) {
                    frame = record->field72 - 2;
                    reverse = 1;
                }
            }
        }
        break;
    }
    const unsigned char *bytes = (const unsigned char *)&record->colours[frame];
    LightColor next((unsigned int)bytes[0], (unsigned int)bytes[1],
                    (unsigned int)bytes[2], (unsigned int)bytes[3]);
    color.r = next.r;
    color.g = next.g;
    color.b = Blue(next);
    color.a = next.a;
}
