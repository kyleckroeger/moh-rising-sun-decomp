// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "Moh3SoundEvents.h"

void GunshotSoundEvent::InitStaticData() {
    s_npcActiveGunshots.clear();
    s_playerActiveGunshots.clear();
    s_npcActiveGunshots.reserve(6);
    s_playerActiveGunshots.reserve(6);
}
