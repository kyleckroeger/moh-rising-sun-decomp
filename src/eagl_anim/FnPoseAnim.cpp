// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/FnPoseAnim.h"
#include "EAGLAnim/RawPoseMath.h"


namespace EAGLAnim {
bool FnPoseAnim::EvalPose(float currTime, const PosePaletteBank *bank, float *sqt) {
    int floorTime = FloatToInt(currTime);
    PoseAnim *anim = static_cast<PoseAnim *>(mpAnim);
    int floorKey;
    bool lerpReqd = false;
    float scale = 0.0f;
    if (currTime <= anim->mTimes[0]) {
        floorKey = 0;
    } else if (currTime >= anim->mTimes[anim->mNumKeys - 1]) {
        floorKey = anim->mNumKeys - 1;
    } else {
        if (mPrevKey < 1) {
            floorKey = 0;
        } else {
            floorKey = mPrevKey;
        }
        if (anim->mTimes[floorKey] <= floorTime) {
            while (floorKey < anim->mNumKeys - 1 && anim->mTimes[floorKey + 1] <= floorTime) {
                floorKey++;
            }
        } else {
            while (floorKey > 0 && anim->mTimes[floorKey] > floorTime) {
                floorKey--;
            }
        }
        if (anim->mNumKeys) {
            float keyTime = anim->mTimes[floorKey];
            lerpReqd = currTime != keyTime;
            if (lerpReqd) {
                float next = anim->mTimes[floorKey + 1];
                scale = (currTime - keyTime) / (next - keyTime);
            }
        }
    }
    mPrevKey = floorKey;
    const PosePalette *palette = bank->GetPalettes()[anim->mPaletteIndex];
    int numQs = palette->mNumQs, numTs = palette->mNumTs;
    unsigned short *dofs = palette->mDofIndices;
    float *data = palette->mPoseData;
    // Each pose stores quaternion records first, then triple records with four-float stride.
    int pose0 = anim->mPoseIndices[floorKey];
    if (lerpReqd) {
        int pose1 = anim->mPoseIndices[floorKey + 1];
        int size = (numQs + numTs) * 4;
        int offset0 = (pose0 + 1) * size - 4;
        int offset1 = (pose1 + 1) * size - 4;
        // Smoothstep before both translation and quaternion interpolation.
        scale *= (3.0f - 2.0f * scale) * scale;
        for (int i = numTs - 1; i >= 0; i--) {
            int dest = dofs[numQs + i];
            sqt[dest] = (data[offset1] - data[offset0]) * scale + data[offset0];
            sqt[dest + 1] = (data[offset1 + 1] - data[offset0 + 1]) * scale + data[offset0 + 1];
            sqt[dest + 2] = (data[offset1 + 2] - data[offset0 + 2]) * scale + data[offset0 + 2];
            offset0 -= 4;
            offset1 -= 4;
        }
        for (int i = numQs - 1; i >= 0; i--) {
            FastQuatBlendF4(scale, data + offset0, data + offset1, sqt + dofs[i]);
            offset0 -= 4;
            offset1 -= 4;
        }
    } else {
        int size = (numQs + numTs) * 4;
        int offset0 = (pose0 + 1) * size - 4;
        for (int i = numTs - 1; i >= 0; i--) {
            int dest = dofs[numQs + i];
            sqt[dest] = data[offset0];
            sqt[dest + 1] = data[offset0 + 1];
            sqt[dest + 2] = data[offset0 + 2];
            offset0 -= 4;
        }
        for (int i = numQs - 1; i >= 0; i--) {
            int dest = dofs[i];
            sqt[dest] = data[offset0];
            sqt[dest + 1] = data[offset0 + 1];
            sqt[dest + 2] = data[offset0 + 2];
            sqt[dest + 3] = data[offset0 + 3];
            offset0 -= 4;
        }
    }
    return true;
}
} // namespace EAGLAnim


namespace EAGLAnim {
unsigned short FnPoseAnim::GetTargetCheckSum() const { return mpAnim->GetTargetCheckSum(); }

FnPoseAnim::FnPoseAnim() {
    mType = AnimTypeId::ANIM_POSEANIM;
    mPrevKey = 0;
}

void FnPoseAnim::SetAnimMemoryMap(AnimMemoryMap *anim) { mpAnim = anim; }

bool FnPoseAnim::GetLength(float &timeLength) const {
    // GR8E69 returns a converted integer zero without consulting the map.
    int frames = 0;
    timeLength = frames;
    return true;
}
} // namespace EAGLAnim
