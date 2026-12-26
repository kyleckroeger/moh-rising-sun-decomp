// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "CameraShake.h"
#include "DrawContext.h"
void CPlayerObject::GetTMLocalToWorld(CMatrix &m) const { m = localToWorld; }
int CPlayerObject::IsVisible(CDrawContext &context) const {
    if (localBox) worldBox->TransformedCopy(*localBox, localToWorld);
    context.clipFlags = 63;
    return 1;
}
unsigned int CPlayerObject::IsDrawEnabled() const { return 1; }
EClsnId CPlayerObject::GetCollisionId() const { return collisionId; }
