// The sound emitters that follow a scene node or stay at a position (GameSoundEmitter.cpp); see docs/Sound.md.
#ifndef GAME_GAME_SOUND_EMITTER_H
#define GAME_GAME_SOUND_EMITTER_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "SoundEvents.h"
#include "../game-containers/TargetTypes.h"
#include "SceneNode.h"
#include "CVector3.h"
class SceneNodeSoundEmitter : public SoundEmitter {
  public:
    WeakPtr<ISceneNode, 8> node; // +4; the name is inferred.
    SceneNodeSoundEmitter() {}
    virtual ~SceneNodeSoundEmitter() {}
    virtual void Clone(SoundEmitter *) const;
    virtual float GetDistance() const;
    virtual int GetAzimuth() const;
    virtual void *GetObjRef() const { return node.Get(); }
    virtual int GetType() { return 0; }
    virtual void *GetFilterDef() const;
    void SetSceneNode(ISceneNode *);
};

class PositionSoundEmitter : public SoundEmitter {
  public:
    float x, y, z; // +4, +8, +12; no CVector3 fourth component.
    PositionSoundEmitter() { x = 0.0f; y = 0.0f; z = 0.0f; }
    virtual ~PositionSoundEmitter() {}
    virtual void Clone(SoundEmitter *) const;
    virtual float GetDistance() const;
    virtual int GetAzimuth() const;
    virtual void *GetObjRef() const { return 0; }
    virtual int GetType() { return 1; }
    void SetPosition(const CVector3 &);
};

typedef char PositionSoundEmitterSizeCheck[sizeof(PositionSoundEmitter) == 16 ? 1 : -1];
#endif
