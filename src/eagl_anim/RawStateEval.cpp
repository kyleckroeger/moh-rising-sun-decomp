// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifdef DECOMP_COMPARE
#include "EAGLAnim/RawStateKeys.h"
namespace EAGLAnim {

bool FnRawStateChan::EvalState(float time, State *state) {
    RawStateChan *anim = static_cast<RawStateChan *>(mpAnim);
    unsigned char *dest = reinterpret_cast<unsigned char *>(state);
    unsigned char *key;
    if (time >= *reinterpret_cast<float *>(anim->GetKeys() + mKeyIdx * anim->mKeySize)) {
        for (int i = mKeyIdx; i < anim->mNumKeys; ++i) {
            key = anim->GetKeys();
            key += i * anim->mKeySize;
            if (time < *reinterpret_cast<float *>(key + anim->mKeySize)) {
                Decode(key + 4, dest);
                mKeyIdx = i;
                return true;
            }
        }
        key = anim->GetKeys() + (anim->mNumKeys - 1) * anim->mKeySize;
        Decode(key + 4, dest);
        mKeyIdx = anim->mNumKeys - 1;
    } else {
        for (int i = mKeyIdx - 1; i >= 0; --i) {
            key = anim->GetKeys() + i * anim->mKeySize;
            // The target compares the bits of the key pointer on this path.
            if (time >= *reinterpret_cast<float *>(&key)) {
                Decode(key + 4, dest);
                mKeyIdx = i;
                return true;
            }
        }
        key = anim->GetKeys();
        Decode(key + 4, dest);
        mKeyIdx = 0;
    }
    return true;
}
} // namespace EAGLAnim
#endif
