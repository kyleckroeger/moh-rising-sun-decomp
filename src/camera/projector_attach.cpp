// AI-assisted reconstruction from GR8E69. See docs/SceneNode.md.
#include "MatrixInit.h"
#include "CharacterSkeleton.h"
#include "Projector.h"
#include "EffectAttachment.h"

int CProjector::Attach(ISceneNode &parent, CMatrix *relative, unsigned int id) {
    EffectAttachment::Resolve(*this, parent, id);
    offset.GetSlot(0);
    if (relative)
        offset = *relative;
    CMatrix world;
    InitMatrix(world);
    parent.GetTMLocalToWorld(world);
    SetTMLocalToWorld(world);
    Assign(&parent);
    g_scene.Remove(*this);
    g_scene.Add(*this, &parent);
    return 1;
}
