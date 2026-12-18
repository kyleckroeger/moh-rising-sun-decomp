// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundManager.h"
#include "SoundQueue.h"

inline SoundEntryBank::~SoundEntryBank() {}
inline SoundEntryStream::~SoundEntryStream() {}

namespace dwi {
template <> inline void list_node<SoundEntryBank>::DestroyValue() {
    data.SoundEntryBank::~SoundEntryBank();
}
template <> inline void list_node<SoundEntryStream>::DestroyValue() {
    data.SoundEntryStream::~SoundEntryStream();
}
template <> inline void list_node<SoundEntryBank>::CopyValue(const SoundEntryBank &value) {
    new (&data) SoundEntryBank(value);
}
template <> inline void list_node<SoundEntryStream>::CopyValue(const SoundEntryStream &value) {
    new (&data) SoundEntryStream(value);
}
} // namespace dwi

SoundSchedule::SoundSchedule() : nextEventID(99) {}

void SoundSchedule::Init() {
    banks.reserve(150);
    streams.reserve(10);
    entries.reserve(160);
}

void SoundSchedule::Shutdown() {
    dwi::list<SoundEntry *>::iterator it(0);
    // The original walks the pointer list without calling the entries.
    for (it = entries.begin(); it != entries.end(); it++) {}
    ResetSoundList(banks);
    ResetSoundList(streams);
    ResetSoundList(entries);
    busses.Shutdown();
}
