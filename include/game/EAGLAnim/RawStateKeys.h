// AI-assisted GR8E69 reconstruction. See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_RAW_STATE_KEYS_H
#define MOH_RAW_STATE_KEYS_H
#include "RawStateChan.h"
namespace EAGLAnim {
inline unsigned char *RawStateChan::GetKeys() {
    if (mNumFields & 1) {
        return reinterpret_cast<unsigned char *>(mDecodeData + mNumFields);
    }
    return reinterpret_cast<unsigned char *>(mDecodeData + mNumFields + 1);
}
} // namespace EAGLAnim
#endif
