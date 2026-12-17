// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"

namespace RCMP {
AV_SUBTITLE_ARRAY::AV_SUBTITLE_ARRAY() {
    subtitles = 0;
    count = 0;
}

AV_SUBTITLE_ARRAY::~AV_SUBTITLE_ARRAY() {
    if (subtitles) {
        delete[] subtitles;
        subtitles = 0;
    }
    count = 0;
}

AV_SUBTITLE *AV_SUBTITLE_ARRAY::GetSubtitle(unsigned int index) {
    if (count < index)
        return 0;
    return &subtitles[index];
}
}
