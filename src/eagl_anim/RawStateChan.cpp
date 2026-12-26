// AI-assisted reconstruction from GR8E69. The whole file; see docs/Animation.md and NOTICE.
#pragma implementation "RawStateChan.h"
#include "EAGLAnim/RawStateChan.h"
#include "EAGLAnim/RawStateKeys.h"

namespace EAGLAnim {
void FnRawStateChan::Decode(unsigned char *src, unsigned char *dest) const {
    RawStateChan *anim = reinterpret_cast<RawStateChan *>(mpAnim);
    unsigned int value = 0;
    unsigned char bit = 0;
    for (int i = 0; i < anim->mNumFields; ++i) {
        unsigned char bits, bytes, offset;
        anim->GetDecodeData(i, bits, bytes, offset);
        switch (bits) {
        case 5:
            value = *reinterpret_cast<unsigned int *>(src);
            src += 4;
            break;
        case 4:
            value = *reinterpret_cast<unsigned short *>(src);
            src += 2;
            break;
        case 3:
            value = *src++;
            break;
        case 2:
            bit += 4;
            value = (*src >> (8 - bit)) & 15;
            break;
        case 1:
            bit += 2;
            value = (*src >> (8 - bit)) & 3;
            break;
        case 0:
            ++bit;
            value = (*src >> (8 - bit)) & 1;
            break;
        }
        if (bit > 7) {
            ++src;
            bit = 0;
        }
        switch (bytes) {
        case 4:
            *reinterpret_cast<unsigned int *>(dest + offset) = value;
            break;
        case 2:
            *reinterpret_cast<unsigned short *>(dest + offset) = value;
            break;
        case 1:
            dest[offset] = value;
            break;
        }
    }
}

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

// AI-assisted reconstruction/adaptation; see docs/Animation.md and NOTICE.

namespace EAGLAnim {
FnRawStateChan::~FnRawStateChan() {}

bool FnRawStateChan::GetLength(float &length) const {
    length = static_cast<float>(reinterpret_cast<RawStateChan *>(mpAnim)->mNumFrames);
    return true;
}

void FnRawStateChan::Eval(float, float time, float *dofs) { EvalState(time, reinterpret_cast<State *>(dofs)); }

// Opaque temporary storage. The virtual test receives the decoded buffer by reference.
struct State {
    unsigned char bytes[80];
};
class StateTest {
  public:
    virtual bool Test(const State &) const = 0;
};
bool FnRawStateChan::FindTime(const StateTest &test, float after, float &found) {
    RawStateChan *anim = static_cast<RawStateChan *>(mpAnim);
    for (int i = 0; i < anim->mNumKeys; i++) {
        unsigned char *key = anim->GetKeys() + i * anim->mKeySize;
        float time = *reinterpret_cast<float *>(key);
        if (time <= after) {
            continue;
        }
        State state;
        Decode(key + 4, state.bytes);
        if (test.Test(state)) {
            found = time;
            return true;
        }
    }
    return false;
}
} // namespace EAGLAnim
