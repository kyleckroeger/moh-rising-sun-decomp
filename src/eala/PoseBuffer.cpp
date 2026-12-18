// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"

static float OutputPoseBuffer[1024];
static float TmpPoseBuffer[3][1024];
static bool PoseBufferUsed[3];

namespace EALA {
namespace Character {

PoseBuffer::PoseBuffer() {
    for (int i = 0; i < 3; ++i) {
        if (!PoseBufferUsed[i]) {
            PoseBufferUsed[i] = true;
            pose = TmpPoseBuffer[i];
            return;
        }
    }
}

PoseBuffer::~PoseBuffer() {
    for (int i = 0; i < 3; ++i) {
        if (pose == TmpPoseBuffer[i])
            PoseBufferUsed[i] = false;
    }
}

float *PoseBuffer::Output() { return OutputPoseBuffer; }

} // namespace Character
} // namespace EALA
