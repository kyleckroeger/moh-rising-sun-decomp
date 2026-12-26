// GR8E69 layout and attributed reference names. See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_FNPOSEBLENDER_H
#define MOH_FNPOSEBLENDER_H
#pragma interface
#include "AnimCore.h"
#include "Skeleton.h"
namespace EAGLAnim {
class FnPoseBlender : public FnAnim {
  public:
    FnPoseBlender();
    static void Blend(int, float, const float *, const float *, float *, const BoneMask *);
    virtual bool EvalSQT(float, float *, const BoneMask *);
    virtual void Eval(float, float, float *);
    virtual ~FnPoseBlender();
    static void operator delete(void *, unsigned int);

  private:
    static inline void LinearBlendF3(float w, const float *a, const float *b, float *out) {
        out[0] = w * (b[0] - a[0]) + a[0];
        out[1] = w * (b[1] - a[1]) + a[1];
        out[2] = w * (b[2] - a[2]) + a[2];
    }
    void AlignRoot(float *);
    void BlendRoot(int, float, float *);
    void BlendRotation(int, float, float *);
    // Stand-ins; see FnPoseBlender.cpp.
    static void UnknownBlend1(float w, const float *a, const float *b, float *out);
    static void UnknownBlend2(float w, const float *a, const float *b, float *out);
    static void UnknownBlend3(float w, const float *a, const float *b, float *out);
    static void UnknownBlend4(float w, const float *a, const float *b, float *out);
    static void UnknownBlend5(float w, const float *a, const float *b, float *out);
    static void UnknownBlend6(float w, const float *a, const float *b, float *out);

    Skeleton *mSkeleton;
    float *mPose[2];
    FnAnim *mAnim[2];
    float mTimeOffset[2];
    int mAlignRootBoneIdx;
    unsigned char unknown_2c[20];
    EAGL::Transform mAlignMatrix;
    float mStartTransTime, mDuration, mEndTransTime;
    bool mResetBuffers[2];
    unsigned char unknown_94[12];
};
} // namespace EAGLAnim
#endif
