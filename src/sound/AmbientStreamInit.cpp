// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "Moh3SoundEvents.h"

void AmbientStreamSoundEvent::InitStaticData() {
    s_entries.clear();
    s_entries.reserve(16);
    s_ActiveAmbiences.clear();
    s_ActiveAmbiences.reserve(2);
}
