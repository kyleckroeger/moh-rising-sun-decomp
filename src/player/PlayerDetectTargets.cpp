// AI-assisted GR8E69 reconstruction. See docs/research/player-detect-targets.md.
#include "PlayerMatrixInit.h"
#include "MatrixProduct.h"
#include "CLine3.h"
#include "Volume.h"
#include "AIBot.h"
#include "../game-containers/TargetTypes.h"

extern CVector3 g_CameraOffset;
extern int g_NumBotsCreated;
extern int g_NumPlayers;
namespace _STL {
template <class Iterator> void sort(Iterator, Iterator);
}

// A view of the search prefix shared with PlayerTargetFind.cpp.
struct TargetSearch : public WeakPtr<CPlayerObject, 8> {
    WeakPtr<ISceneNode, 8> chosen;
    TargetInfo targets[8];
    int count;
};

static inline void BuildCamera(CMatrix &local, CMatrix &world, CMatrix &transform, TargetSearch *self) {
    local.BuildTrans(g_CameraOffset);
    float pitch = ((CPlayerObject *)self->GetSubject())->pitch;
    RotatePlayerView(local, CVector3(1.0f, 0.0f, 0.0f), -pitch);
    MultiplyRows(world.row, local, transform);
}

void CPlayerObject::TargetFind::DetectTargets(CMatrix &transform) {
    TargetSearch *self = (TargetSearch *)this;
    const float reach = 150.0f;
    const float minimum = 0.01f / reach;
    CMatrix storage;
    CMatrix &local = InitMatrix(storage);
    CMatrix world;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    BuildCamera(local, world, transform, self);
    CVector3 forward = world.GetFront();
    float length = sqrtf(forward.LengthSquared());
    if (length != 0.0f)
        forward *= 1.0f / length;
    forward *= reach;
    CVector3 eye = world.GetPos();
    CVector3 end = eye;
    end += forward;
    CLine3 ray(eye, end);

    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *bot = g_BotMan.bots[i];
        if (bot->GetHealth() <= 0.0f) continue;
        CVector3 point;
        ((ISceneNode *)bot)->GetPosition(point);
        point.z += 0.6f;
        if (bot->fireBlockState == 5) point.z += 1.25f;
        else if (bot->crouching) point.z += 1.5f;
        CVector3 closest;
        float t;
        ray.GetProjection(point, closest, t);
        if (t < minimum || t > 1.0f) continue;
        CVector3 delta = point;
        delta -= closest;
        float distance = sqrtf(delta.LengthSquared());
        if (distance > 1.0f) continue;
        int team = ((IMovingSceneNode *)bot)->GetTeam();
        int ownerTeam = ((IMovingSceneNode *)self->GetSubject())->GetTeam();
        unsigned char flag = 2;
        if (team == ownerTeam) flag = 1;
        AddTarget((ISceneNode *)bot, point, distance * t, flag);
    }

    for (int i = 0; i < g_NumPlayers; ++i) {
        CPlayerObject *player = g_scene.GetPlayer(i);
        if (player == (CPlayerObject *)self->GetSubject() || player->flags.headingOverride) continue;
        CVector3 point;
        ((ISceneNode *)player)->GetPosition(point);
        point.z += 0.6f;
        CVector3 closest;
        float t;
        ray.GetProjection(point, closest, t);
        if (t < minimum || t > 1.0f) continue;
        CVector3 delta = point;
        delta -= closest;
        float distance = sqrtf(delta.LengthSquared());
        if (distance > 1.0f) continue;
        int team = ((IMovingSceneNode *)player)->GetTeam();
        int ownerTeam = ((IMovingSceneNode *)self->GetSubject())->GetTeam();
        unsigned char flag = 2;
        if (team == ownerTeam) flag = 1;
        AddTarget((ISceneNode *)player, point, distance * t, flag);
    }

    // All eight records participate. ClearTargets gives unused records the sentinel distance.
    _STL::sort(self->targets, self->targets + 8);
    // A single unobstructed line keeps the whole sorted list.
    for (int i = 0; i < self->count && self->targets[i].field_00.GetSubject(); ++i) {
        IVolume *worldVolume = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CLine3 line(eye, *(CVector3 *)&self->targets[i].field_20);
        CCollision collision;
        if (worldVolume->TestCollision(line, collision, false) == 1)
            return;
    }
    ClearTargets();
}
