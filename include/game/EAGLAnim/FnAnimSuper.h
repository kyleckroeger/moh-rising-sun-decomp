// The root of every animation function. A header of its own is inferred: MemoryPoolManager.cpp has the only copy of the
// destructor and the class table, but not of the tables of the other classes in AnimCore.h.
#ifndef MOH_EAGLANIM_FNANIMSUPER_H
#define MOH_EAGLANIM_FNANIMSUPER_H
// Every file writes a weak copy of the destructor and the table, and the linker kept MemoryPoolManager.cpp's. The other
// files leave theirs out here.
#ifndef FN_ANIM_SUPER_COPY
#pragma interface
#endif

namespace EAGLAnim {
// Original symbols: _vt.Q28EAGLAnim11FnAnimSuper (24 bytes: one virtual), _._Q28EAGLAnim11FnAnimSuper.
struct FnAnimSuper {
    FnAnimSuper() {}
    virtual ~FnAnimSuper() {}
};
} // namespace EAGLAnim

#endif
