// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

int SoundEntryStream::IsFinished() { return requestState == 3; }
