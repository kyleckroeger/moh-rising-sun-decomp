// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md.
#include "CameraShake.h"
#include "Box.h"
// Only the fields the player's Draw compares; names are descriptive.
struct DrawViewOwner { unsigned char unknown_0[24]; int ownerIndex; };
class CDrawContext {
  public:
    unsigned char unknown_0[276];
    DrawViewOwner *view;
};
void CAnimatedPlayer::Draw(CDrawContext &context) {
    if (context.view->ownerIndex != *(const int *)&player->viewWordHigh) CSoldierObject::Draw(context);
}
void CAnimatedPlayer::UpdateAnimation(float elapsed) { CAnimObject::UpdateAnimation(elapsed); }
void CAnimatedPlayer::SetPlayer(CPlayerObject *value) { player = value; }
void CAnimatedPlayer::SetFlocoParams(float rate, int count) {
    flocoRate = rate;
    flocoCount = count;
}
void CAnimatedPlayer::GetFlocoParams(float &rate, int &count) {
    rate = flocoRate;
    count = flocoCount;
}
IVolume *CAnimatedPlayer::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localVolumeType3;
    case 0:
    case 1:
    case 2:
        return localVolumeType0;
    case 4:
        return 0;
    default:
        return 0;
    }
}
IVolume *CAnimatedPlayer::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldVolumeType3;
    case 0:
    case 1:
    case 2:
        return worldVolumeType0;
    case 4:
        return 0;
    default:
        return 0;
    }
}
void CAnimatedPlayer::UpdateLocalBoundingVolume(ISceneNode::EVolumeType type, const CVector3 &min, const CVector3 &max) {
    if (type == 3) ((CVolBox *)localVolumeType3)->SetCorners(min, max);
}
