// AI-assisted reconstruction with reference to kyleckroeger's Frontline sexithndl.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SndSystem.h"

void SNDREAL_exithandler() {
    Snd::System::Restore();
}
