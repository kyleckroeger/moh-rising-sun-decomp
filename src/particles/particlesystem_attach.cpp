// AI-assisted reconstruction from GR8E69. See docs/SceneNode.md.
#include "CharacterSkeleton.h"
#include "ParticleRecipe.h"
#include "EffectAttachment.h"

#if defined(DECOMP_COMPARE)
int CParticleSystem::Attach(ISceneNode &parent, CMatrix *relative, unsigned int id) {
    EffectAttachment::Resolve(*this, parent, id);
    matrix100.GetSlot(0);
    if (relative)
        matrix100 = *relative;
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
