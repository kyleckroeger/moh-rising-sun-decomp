// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

SoundEntryStream::SoundEntryStream() {
    stream = -12;
    requestState = 3;
    remainingMs = 0;
    fileOffset = -1;
    nextHandle = -1;
    field_ec = -1;
}
