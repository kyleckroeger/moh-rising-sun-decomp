// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
inline SoundEntryBank::~SoundEntryBank() {}
inline SoundEntryStream::~SoundEntryStream() {}

dwi::list_iter<SoundEntry *> SoundSchedule::Remove(dwi::list_iter<SoundEntry *> pos) {
    SoundEntry *entry = *pos;
    if (entry->GetTypeID() == 0) {
        for (dwi::list<SoundEntryBank>::iterator it = banks.begin(); it != banks.end(); it++) {
            if (*pos == &*it) {
                EraseSoundCopy(banks, it);
                break;
            }
        }
    } else if (entry->GetTypeID() == 1) {
        for (dwi::list<SoundEntryStream>::iterator it = streams.begin(); it != streams.end(); it++) {
            if (*pos == &*it) {
                EraseSoundCopy(streams, it);
                break;
            }
        }
    }
    return entries.erase(pos);
}
#endif
