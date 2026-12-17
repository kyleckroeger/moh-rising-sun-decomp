// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"

namespace RCMP {
AV_SUBTITLE *AV_SUBTITLE_ARRAY::FindSubtitle(unsigned int frame) {
    if (!count)
        return 0;
    AV_SUBTITLE *entries = subtitles;
    int low = -1, high = count;
    while (high - low > 1) {
        int mid = (high + low) / 2;
        if (frame <= entries[mid].frameNumber)
            high = mid;
        else
            low = mid;
    }
    int index = high - 1;
    if (index < 0)
        index = 0;
    int last = (int)count - 1;
    if (last > index)
        last = index;
    return &entries[last];
}
} // namespace RCMP
