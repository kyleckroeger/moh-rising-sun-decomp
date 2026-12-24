// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"
#include "TARExtension.h"

extern "C" {
unsigned int LOCALE_getstate(void *, int);
void *LOCALE_getstr(void *, int);
const int *SHAPE_hotspots(const SHAPE *);
}

namespace RCMP {
// Reconstruct the same unscaled rectangle as Draw. Wrapping consumes only its width.
static inline void GetSubtitleBounds(const AV_SUBTITLE *line, const ShapeTable *shapes,
                                     float &left, float &top, float &width, float &height) {
    left = line->posX;
    top = line->posY;
    width = line->width;
    height = line->height;

    if (!shapes || !line->texture) return;
    const int *points = SHAPE_hotspots(line->texture->GetShape());
    if (points[-1] != 2) return;

    int x = points[0];
    int y = points[1];
    int right = points[2];
    int bottom = points[3];
    left = x;
    top = y;
    width = right - x;
    height = bottom - y;
}

void VD_SUBTITLE::CreateWrappedStrings() {
    for (unsigned int i = 0; i < array->GetNumberOfSubtitle(); i++) {
        AV_SUBTITLE *subtitle = array->GetSubtitle(i);
        if (subtitle->shapeIndex < tarCount)
            subtitle->texture = tars[subtitle->shapeIndex];
        else
            subtitle->texture = 0;
        float left, top, width, height;
        GetSubtitleBounds(subtitle, shapes, left, top, width, height);

        if (wideText) {
            bool owned = false;
            unsigned short *wrapped = 0;
            unsigned short *text = 0;
            unsigned int id = subtitle->strID;
            if (id < LOCALE_getstate(data, 2)) {
                text = (unsigned short *)LOCALE_getstr(data, subtitle->strID);
                WordWrapString(font, width, text, &wrapped, &owned);
                if (!owned)
                    wrapped = 0;
            }
            subtitle->source = text;
            subtitle->wrapped = wrapped;
        } else {
            bool owned = false;
            char *wrapped = 0;
            char *text = 0;
            unsigned int id = subtitle->strID;
            if (id < LOCALE_getstate(data, 2)) {
                text = (char *)LOCALE_getstr(data, subtitle->strID);
                WordWrapString(font, width, text, &wrapped, &owned);
                if (!owned)
                    wrapped = 0;
            }
            subtitle->source = text;
            subtitle->wrapped = wrapped;
        }
    }
}
} // namespace RCMP
