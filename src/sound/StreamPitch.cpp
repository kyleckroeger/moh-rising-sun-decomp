// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

void SoundEntryStream::SetSndPitch(int value) { SNDSTRM_pitchmult(stream, value); }
