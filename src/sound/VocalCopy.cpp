// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "NPCVocal.h"

NPCVocalData::NPCVocalData(const NPCVocalData &other) {
    *this = other;
}

NPCVocalData &NPCVocalData::operator=(const NPCVocalData &other) {
    object = other.object;
    handle = other.handle;
    gate = other.gate;
    type = other.type;
    counting = other.counting;
    return *this;
}

void NPCVocalData::DecrementObjGate(float elapsed) {
    gate -= elapsed;
}
