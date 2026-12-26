// AI-assisted reconstruction from GR8E69. The whole file; see docs/Animation.md and NOTICE.
#include <stdio.h>
#include "EAGLAnim/RawPoseChannel.h"
#include "EAGLAnim/RawPoseMath.h"

namespace EAGLAnim {
void RawPoseChannel::InitAnimMemoryMap(AnimMemoryMap *anim) {
    RawPoseChannel *channel = reinterpret_cast<RawPoseChannel *>(anim);
    int sigSize = channel->GetSigSize();
    int *sig = channel->GetNonInterpSig();
    int i;
    for (i = 0; i < sigSize;) {
        int count = *sig++;
        i++;
        for (int j = 0; j < count; j++, sig++) {
            i++;
            switch (*sig) {
            case EUL:
                *sig = reinterpret_cast<int>(EulF3);
                break;
            case QUAT:
                *sig = reinterpret_cast<int>(QuatF4);
                break;
            case TRAN:
                *sig = reinterpret_cast<int>(TranF3);
                break;
            default:
                printf("Bad signature channel type\n");
                break;
            }
        }
    }
    sig = channel->GetInterpSig();
    for (i = 0; i < sigSize;) {
        int count = *sig++;
        i++;
        for (int j = 0; j < count; j++, sig++) {
            i++;
            switch (*sig) {
            case EUL:
                *sig = reinterpret_cast<int>(EulF3Interp);
                break;
            case QUAT:
                *sig = reinterpret_cast<int>(QuatF4Interp);
                break;
            case TRAN:
                *sig = reinterpret_cast<int>(TranF3Interp);
                break;
            default:
                printf("Bad signature channel type\n");
                break;
            }
        }
    }
}

void RawPoseChannel::Eval(float frameTime, float *outputPose, bool interp, const BoneMask *boneMask) {
    int frame0 = FloatToInt(frameTime);
    if (frame0 < 0) {
        EvalFrame(0, outputPose, boneMask);
    } else if (frame0 >= GetNumFrames() - 1) {
        EvalFrame(GetNumFrames() - 1, outputPose, boneMask);
    } else {
        float t = frameTime - static_cast<float>(frame0);
        if (t != 0.0f && interp) {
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

void RawPoseChannel::EvalFrame(int frame, float *outputPose, const BoneMask *boneMask) {
    int *sig = GetNonInterpSig();
    float *data = GetFrame(frame);
    int *sigEnd = GetInterpSig();
    float *pose = outputPose;
    typedef void (*EvalFunc)(float *&, float *);
    EvalFunc eval;
    int i, count;
    if (!boneMask) {
        while (sig < sigEnd) {
            count = *sig++;
            for (i = 0; i < count; i++) {
                eval = reinterpret_cast<EvalFunc>(*sig++);
                eval(data, pose + 4);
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
                    eval = reinterpret_cast<EvalFunc>(*sig++);
                    eval(data, pose + 4);
                }
            } else {
                for (i = 0; i < count; i++) {
                    eval = reinterpret_cast<EvalFunc>(*sig++);
                    if (eval == EulF3 || eval == TranF3)
                        data += 3;
                    else if (eval == QuatF4)
                        data += 4;
                }
            }
            pose += 12;
            bone++;
        }
    }
}
} // namespace EAGLAnim
