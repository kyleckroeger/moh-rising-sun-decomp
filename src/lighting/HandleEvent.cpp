// AI-assisted reconstruction from GR8E69. See docs/LightVolumes.md.
#include "Light.h"

void CLight::HandleEvent(ISubject *subject, ESubjectEvent event) {
    switch ((int)event) {
    case 1:
    case 2: {
        CMatrix m;
        CMatrix *p = &m;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        ((ISceneNode *)subject)->GetTMLocalToWorld(*p);
        SetTMLocalToWorld(*p);
        break;
    }
    case 4:
    case 8:
        Detach();
        MarkForDestruction(3);
        break;
    }
}
