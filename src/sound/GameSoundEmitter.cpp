// AI-assisted reconstruction of the sound emitters that follow a scene node or stay at a position; see docs/Sound.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "GameSoundEmitter.h"
#include "PlacementNew.h"
#include "SceneNode.h"
#include "PlayerObject.h"
#include "ListenerDirection.h"
extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);
extern int g_bInMultiplayerMode;
int CalculateAzimuth(const CVector3 &, const CPlayerObject *);
// A player is a scene node; the shared CPlayerObject view declares no base class.
static inline const ISceneNode *PlayerNode(const CPlayerObject *player) { return (const ISceneNode *)player; }

void SceneNodeSoundEmitter::SetSceneNode(ISceneNode *sceneNode) {
    node.Assign(sceneNode);
}

void SceneNodeSoundEmitter::Clone(SoundEmitter *out) const {
    if (out) {
        new (out) SceneNodeSoundEmitter;
        ((SceneNodeSoundEmitter *)out)->SetSceneNode(node.Get());
    }
}

float SceneNodeSoundEmitter::GetDistance() const {
    float distance = 3.4028235e38f;
    if (node) {
        CVector3 position;
        CVector3 listener;
        node->GetPosition(position);
        if (g_bInMultiplayerMode)
            PlayerNode(g_scene.FindClosestPlayer(position))->GetPosition(listener);
        else
            PlayerNode(g_scene.GetPlayer(0))->GetPosition(listener);
        position -= listener;
        distance = sqrtf(position.LengthSquared());
    }
    return distance;
}

int SceneNodeSoundEmitter::GetAzimuth() const {
    int azimuth = 0;
    if (node) {
        CVector3 position;
        node->GetPosition(position);
        if (g_bInMultiplayerMode)
            azimuth = CalculateAzimuth(position, g_scene.FindClosestPlayer(position));
        else
            azimuth = CalculateAzimuth(position, g_scene.GetPlayer(0));
    }
    return azimuth;
}

void *SceneNodeSoundEmitter::GetFilterDef() const {
    if (node && node->AsSoldierObject())
        return node->AsSoldierObject()->GetLipSyncFilterDef();
    return 0;
}

float PositionSoundEmitter::GetDistance() const {
    CVector3 listener;
    CVector3 position(x, y, z);
    if (g_bInMultiplayerMode)
        PlayerNode(g_scene.FindClosestPlayer(position))->GetPosition(listener);
    else
        PlayerNode(g_scene.GetPlayer(0))->GetPosition(listener);
    listener -= position;
    return sqrtf(listener.LengthSquared());
}

int PositionSoundEmitter::GetAzimuth() const {
    CVector3 position(x, y, z);
    int azimuth;
    if (g_bInMultiplayerMode)
        azimuth = CalculateAzimuth(position, g_scene.FindClosestPlayer(position));
    else
        azimuth = CalculateAzimuth(position, g_scene.GetPlayer(0));
    return azimuth;
}

void PositionSoundEmitter::Clone(SoundEmitter *out) const {
    if (out)
        new (out) PositionSoundEmitter(*this);
}

void PositionSoundEmitter::SetPosition(const CVector3 &v) {
    x = v.x;
    y = v.y;
    z = v.z;
}

int CalculateAzimuth(const CVector3 &position, const CPlayerObject *player) {
    int azimuth = 0;
    const ISceneNode *listener = (const ISceneNode *)player;
    CVector3 origin;
    listener->GetPosition(origin);
    CVector3 delta;
    Difference(delta, position, origin);
    CMatrix world;
    listener->GetTMLocalToWorld(world);
    CMatrix inverse;
    inverse.FastInverse(world);
    CVector3 rotated;
    RotateDirection(rotated, delta, inverse);
    delta = rotated;
    delta.z = 0.0f;
    if (!(delta.LengthSquaredXY() <= 0.0001f)) {
        const float turnsPerRadian = 1.0f / 6.283185307179586f;
        azimuth = (unsigned short)(int)(atan2f(delta.x, delta.y) * turnsPerRadian * 65536.0f);
    }
    return azimuth;
}
