// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#include "AIBot.h"

CVector3 CBotObject::GetFollowTeammatePos() {
    CVector3 position;
    ((ISceneNode *)followTarget)->GetPosition(position);
    return position;
}
