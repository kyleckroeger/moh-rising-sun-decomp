// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/RawStateChan.h"
namespace EAGLAnim {
inline unsigned char *RawStateChan::GetKeys() {
    if (mNumFields & 1) {
        return reinterpret_cast<unsigned char *>(mDecodeData + mNumFields);
    }
    return reinterpret_cast<unsigned char *>(mDecodeData + mNumFields + 1);
}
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
