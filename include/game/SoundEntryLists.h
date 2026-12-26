// AI-assisted reconstruction from GR8E69. See docs/Sound.md. The header name is a project choice.
#ifndef GAME_SOUND_ENTRY_LISTS_H
#define GAME_SOUND_ENTRY_LISTS_H
#include "PlacementNew.h"
#include "SoundManager.h"

inline SoundEntryBank::~SoundEntryBank() {}
inline SoundEntryStream::~SoundEntryStream() {}

// Bank and stream entries are constructed in place in reused list nodes.
namespace dwi {
template <> inline void list_node<SoundEntryBank>::DestroyValue() {
    data.SoundEntryBank::~SoundEntryBank();
}
template <> inline void list_node<SoundEntryStream>::DestroyValue() {
    data.SoundEntryStream::~SoundEntryStream();
}
template <> inline void list_node<SoundEntryBank>::CopyValue(const SoundEntryBank &value) {
    new (Place(&data)) SoundEntryBank(value);
}
template <> inline void list_node<SoundEntryStream>::CopyValue(const SoundEntryStream &value) {
    new (Place(&data)) SoundEntryStream(value);
}
} // namespace dwi
#endif
