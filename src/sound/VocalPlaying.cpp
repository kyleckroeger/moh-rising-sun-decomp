// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

#ifdef DECOMP_COMPARE
int NPCVocalMan::GetVocalTypePlaying(const void *object) const {
    int type = 0;
    if (!object) return 0;
    for (Iterator it = playing.begin(); it != playing.end(); it++) {
        if ((*it).object.Get() == object) type = (*it).type;
    }
    return type;
}
#endif
