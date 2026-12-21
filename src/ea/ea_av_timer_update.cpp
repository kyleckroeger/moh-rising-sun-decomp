// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include "AvPlayer.h"

void RCMP::AV_MS_TIMER::Update() {
    Accumulate(OSGetTime());
}
