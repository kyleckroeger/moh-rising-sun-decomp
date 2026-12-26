// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original static_obj.cpp; member names are descriptive.
#include "SceneObjects.h"
#include "ObserverTypes.h"

void CStaticObject::SetAttachedLight(CLight *light, const CVector3 &offset) {
    WeakPtr<CLight, 8> &ref = attachedLight;
    ref.Assign((ISubject *)light);
    if (ref) {
        attachedLightOffset = offset;
        CMatrix matrix;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        ((ISceneNode *)this)->GetTMLocalToWorld(matrix);
        matrix.PreTranslate(attachedLightOffset);
        ((IMovingSceneNode *)ref.GetSubject())->SetTMLocalToWorld(matrix);
    }
}
