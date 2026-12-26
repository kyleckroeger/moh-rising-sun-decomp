// AI-assisted scoped reconstruction from GR8E69; see docs/LightVolumes.md.
#ifndef GAME_LIGHT_H
#define GAME_LIGHT_H
#pragma interface
#include "CMatrix.h"
#include "SceneNode.h"
#include "BPD.h"
#include "Color.h"
#include "FreePool.h"
#include "LightColor.h"

// CLight's table at 0x802e8f48 follows the IMovingSceneNode slot map and adds
// GetPropertyID at slot 89. Field names are descriptive. Later storage is still unresolved.
class CLight : public IMovingSceneNode {
  public:
    enum EDefaultLights { DefaultLightFirst = 0 };
    static void SetDefaultLight(EDefaultLights, const CVector3 &, CColor, float);
    static void SetLightBlock(BPDLightVolume *, CDrawContext *, float);
    CLight *previousLight, *nextLight; // +0x38; the scene's list of lights.
    CMatrix localToWorld;
    CMatrix attachTransform;  // Multiplied by the parent's world matrix in BeginUpdate.
    ISceneNode *parent;       // Cleared by Detach.
    unsigned int attachSlot;  // Attach's third argument.
    LightColor color;
    float field_d8;
    float radius;

    CLight();
    virtual ~CLight();
    void HandleEvent(ISubject *, ESubjectEvent);
    static BPDLightVolume *GetDefaultLightVolume();
    static void Register(void *, int);
    static void InitClass(CScene *);
    static void ShutdownClass();
    static void ResetClass();
    static void DestroyByPropertyID(unsigned int);
    static CLight *Create(unsigned int);
    static CLight *Create(void *);
    void BeginUpdate(float);
    void MarkForDestruction(int);
    void Destroy();
    void AttemptUpdate(float);
    void CommitUpdate();
#ifdef GAME_WHOLE_FILE
    CVector3 RemovedFunction1() const; // Stand-ins; see light.cpp.
    CVector3 RemovedFunction2() const;
#endif
    void Reset();
    void PreTransform(const CMatrix &);
    void Transform(const CMatrix &);
    void SetTMLocalToWorld(const CMatrix &);
    void SetPosition(const CVector3 &);
    void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &);
    void Move(const CVector3 &);
    int Attach(ISceneNode &, CMatrix *, unsigned int);
    int Detach();
    void Rotate(const CVector3 &, float);
    void Pitch(float);
    void Roll(float);
    void Yaw(float);
    void Orthonormalize();
    void GetTMLocalToWorld(CMatrix &) const;
    void GetPosition(CVector3 &) const;
    void GetRightward(CVector3 &) const;
    void GetForward(CVector3 &) const;
    void GetUpward(CVector3 &) const;
    int IsVisible(CDrawContext &) const;
#ifdef GAME_WHOLE_FILE
    virtual int GetPropertyID() { return 0; }
    CLight *AsLight() { return this; }
    const CLight *AsLight() const { return this; }
#else
    CLight *AsLight();
    const CLight *AsLight() const;
    virtual int GetPropertyID();
#endif
};

class CPropertyAnimLight : public CLight {
  public:
    MOH_animatedLight_Struct *record;
    short frame;
    unsigned int reverse : 1; // Set while a back-and-forth light runs backward.
    unsigned char unknown_e8[8];
    CPropertyAnimLight *next; // Pool list link used by CAnimLightManager::Destroy.
    unsigned char unknown_f4[12]; // The pool element is 256 bytes in InitClass and ResetClass.

    CPropertyAnimLight(MOH_animatedLight_Struct *);
    ~CPropertyAnimLight();
    void InitFromProperty();
    void Destroy();
    void BeginUpdate(float);
#ifdef GAME_WHOLE_FILE
    int GetPropertyID() { return record->core.field38; }
#else
    int GetPropertyID();
#endif
};

class CInstancedAnimLight;
typedef FreePool<CPropertyAnimLight> AnimLightPool;

// Scoped view: registered patterns at +0x38/+0x3c, the scene at +0x40, and pools at +0x44
// (instanced lights) and +0x58 (property lights).
class CAnimLightManager : public ISceneNode {
  public:
    CAnimLightManager();
#ifndef GAME_WHOLE_FILE // The original's destructor is the implicit one, in linker-once storage.
    virtual ~CAnimLightManager();
#endif
    void *patterns;
    int patternCount;
    CScene *scene; // +0x40
    AnimLightPool instancedLights;
    AnimLightPool propertyLights;
    void Destroy(CInstancedAnimLight *);
    void Destroy(CPropertyAnimLight *);
    void InitClass(CScene *);
    void ShutdownClass();
    void ResetClass();
    CLight *Create(unsigned int);
    CLight *Create(MOH_animatedLight_Struct *);
};

#endif
