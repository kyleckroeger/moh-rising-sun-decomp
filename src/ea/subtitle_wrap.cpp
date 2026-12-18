// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#if defined(DECOMP_COMPARE)
#include "RcmpSubtitle.h"
#include "TARExtension.h"

extern "C" {
unsigned int LOCALE_getstate(void *, int);
void *LOCALE_getstr(void *, int);
const int *SHAPE_hotspots(const SHAPE *);
}

namespace RCMP {
void VD_SUBTITLE::CreateWrappedStrings() {
    for (unsigned int i = 0; i < array->GetNumberOfSubtitle(); i++) {
        AV_SUBTITLE *subtitle = array->GetSubtitle(i);
        if (subtitle->shapeIndex < tarCount)
            subtitle->texture = tars[subtitle->shapeIndex];
        else
            subtitle->texture = 0;
        unsigned int originalWidth = subtitle->width;
        float width;
        const int *points;
        if (shapes && subtitle->texture &&
            (points = SHAPE_hotspots(subtitle->texture->GetShape()))[-1] == 2)
            width = (float)(points[2] - points[0]);
        else
            width = (float)originalWidth;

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
#endif
