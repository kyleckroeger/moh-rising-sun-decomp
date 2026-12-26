// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md. CAnimatedPlayer: the body other players see in
// multiplayer, a soldier that follows its CPlayerObject. Method names, parameter types and slot order come from the symbols
// and the original table; member names are descriptive.
#ifndef GAME_ANIMATED_PLAYER_H
#define GAME_ANIMATED_PLAYER_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "SoldierObject.h"
class CPlayerObject;

class CAnimatedPlayer : public CSoldierObject {
  public:
    CAnimatedPlayer();
    virtual ~CAnimatedPlayer();
    virtual void Init();
    virtual void InitAI(); // Slot 114.
    virtual void CleanUp();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void PostUpdate(float);
    virtual void Draw(CDrawContext &);
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual CAnimatedPlayer *AsAnimatedPlayerObject();
    virtual const CAnimatedPlayer *AsAnimatedPlayerObject() const;
    virtual void UpdateAnimation(float);
    virtual void SetScript(BSObject *);
    virtual void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3 &, const CVector3 &);
    virtual int LineAlmostCollided(CBullet *) const;
    virtual float GetValue(const char *);
    virtual void GetAimTarget(CVector3 &) const;
    virtual void EnableAimModifier(bool);
    void SetPlayer(CPlayerObject *);
    void SetFlocoParams(float, int);
    void GetFlocoParams(float &, int &);
    int GetWeaponSlot(CWeapon *);

    unsigned char unknown_1608[0x1610 - 0x1608];
    CPlayerObject *player; // +0x1610
    float flocoHeading;    // +0x1614; the heading PostUpdate turns toward the player's.
    float flocoRate;       // +0x1618
    int flocoCount;        // +0x161c
    CheckedMatrix field_1620; // +0x1620; initialized to slot zero.
};
#endif
