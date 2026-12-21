// AI-assisted reconstruction/adaptation. See docs/Animation.md and NOTICE.
#include "EAGLAnim/RawPoseChannel.h"

namespace EAGLAnim {
// The zero after the conversion bias occupies only four bytes before EulF3.
static const float zero[1] __attribute__((section(".rodata.zero"))) = {0.0f};

void RawPoseChannel::Eval(float frameTime, float *outputPose, bool interp, const BoneMask *boneMask) {
    int frame0 = FloatToInt(frameTime);
    if (frame0 < 0) {
        EvalFrame(0, outputPose, boneMask);
    } else if (frame0 >= GetNumFrames() - 1) {
        EvalFrame(GetNumFrames() - 1, outputPose, boneMask);
    } else {
        float t = frameTime - static_cast<float>(frame0);
        if (t != zero[0] && interp) {
            int *sig = GetInterpSig();
            float *data0 = GetFrame(frame0);
            float *data1 = GetFrame(frame0 + 1);
            int *sigEnd = sig + GetSigSize();
            float *pose = outputPose;
            typedef void (*InterpFunc)(float, float *&, float *&, float *);
            InterpFunc eval;
            int i, count;
            if (!boneMask) {
                while (sig < sigEnd) {
                    count = *sig++;
                    for (i = 0; i < count; i++) {
                        eval = reinterpret_cast<InterpFunc>(*sig++);
                        eval(t, data0, data1, pose + 4);
                    }
                    pose += 12;
                }
            } else {
                int bone = 0;
                while (sig < sigEnd) {
                    count = *sig++;
                    bool selected = boneMask->GetBone(bone);
                    if (selected) {
                        for (i = 0; i < count; i++) {
                            eval = reinterpret_cast<InterpFunc>(*sig++);
                            eval(t, data0, data1, pose + 4);
                        }
                    } else {
                        for (i = 0; i < count; i++) {
                            eval = reinterpret_cast<InterpFunc>(*sig++);
                            if (eval == EulF3Interp || eval == TranF3Interp) {
                                data0 += 3;
                                data1 += 3;
                            } else if (eval == QuatF4Interp) {
                                data0 += 4;
                                data1 += 4;
                            }
                        }
                    }
                    pose += 12;
                    bone++;
                }
            }
        } else {
            EvalFrame(frame0, outputPose, boneMask);
        }
    }
}
} // namespace EAGLAnim
