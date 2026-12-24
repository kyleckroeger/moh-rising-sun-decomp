// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLAnim/RawStateKeys.h"
namespace EAGLAnim {

static inline unsigned char RawKeyStride(const RawStateChan *anim) {
    return anim->mKeySize;
}

static inline unsigned char *RawKeyData(RawStateChan *anim) {
    unsigned short *data = anim->mDecodeData + anim->mNumFields;
    unsigned short *keys;
    if (anim->mNumFields & 1) {
        keys = data;
    } else {
        keys = data + 1;
    }
    return reinterpret_cast<unsigned char *>(keys);
}

bool FnRawStateChan::EvalState(float time, State *state) {
    RawStateChan *anim = static_cast<RawStateChan *>(mpAnim);
    unsigned char *dest = reinterpret_cast<unsigned char *>(state);
    unsigned char *key;
    if (time >= *reinterpret_cast<float *>(anim->GetKeys() + mKeyIdx * anim->mKeySize)) {
        for (int i = mKeyIdx; i < anim->mNumKeys; ++i) {
            key = RawKeyData(anim) + i * RawKeyStride(anim);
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
            key = RawKeyData(anim) + i * RawKeyStride(anim);
            // The backward search compares the key pointer bits as a float.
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
