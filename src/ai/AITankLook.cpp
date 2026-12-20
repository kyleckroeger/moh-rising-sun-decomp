// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AIBehavior.h"
#include "SceneObjects.h"

ISceneNode *CAITankObject::GetSceneNode() { return sceneNode; }

void CAITankObject::GetLookDirection(CVector3 &forward, CVector3 &position) {
    CMatrix storage;
    CMatrix &matrix = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    ((CTankObject *)sceneNode)->GetLookMatrix(matrix);
    forward = matrix.GetFront();
    position = matrix.GetPos();
}
