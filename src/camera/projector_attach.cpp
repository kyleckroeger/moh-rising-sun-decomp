// AI-assisted reconstruction from GR8E69. See docs/SceneNode.md.
#include "CharacterSkeleton.h"
#include "Projector.h"
#include "EffectAttachment.h"

#if defined(DECOMP_COMPARE)
int CProjector::Attach(ISceneNode &parent, CMatrix *relative, unsigned int id) {
    EffectAttachment::Resolve(*this, parent, id);
    offset.GetSlot(0);
    if (relative)
        offset = *relative;
    CMatrix storage;
    CMatrix &world = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    parent.GetTMLocalToWorld(world);
    SetTMLocalToWorld(world);
    Assign(&parent);
    g_scene.Remove(*this);
    g_scene.Add(*this, &parent);
    return 1;
}
#endif
