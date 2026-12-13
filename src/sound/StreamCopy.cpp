// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

#include "PlacementNew.h"

SoundEntryStream::SoundEntryStream(const SoundEntryStream &o)
    : SoundEntry(o), stream(o.stream), requestState(o.requestState),
      remainingMs(o.remainingMs), fileOffset(o.fileOffset), nextHandle(o.nextHandle) {}

void SoundEntryStream::Clone(SoundEntry *out) const {
    if (out) new(out) SoundEntryStream(*this);
}
