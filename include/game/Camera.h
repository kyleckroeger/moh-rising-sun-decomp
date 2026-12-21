#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H
#pragma interface
// AI-assisted scoped reconstruction from GR8E69; see docs/Camera.md.
// Field names are descriptive. The camera slot occupies 0x2c0 bytes.
// Only the copy constructor is declared. Unnamed storage may belong to base classes.
#include "CMatrix.h"
#include "Frustum.h"
#include "SceneNode.h"
struct BSObject;
class CCamera : public IMovingSceneNode {
public:
    CCamera(const CCamera &);
    // The observed IObserver prefix occupies the first 0x18 bytes.
    unsigned char unknown_18[0x20 - 0x18];
    // Objects whose +8 float receives a position component in AttemptUpdate.
    struct CFollower {
        unsigned char unknown_0[8];
        float value;
    } *followers[4];
    unsigned char unknown_30[0x38 - 0x30];
    float nearClip, farClip;
    float projectionX, projectionY;
    unsigned char unknown_48[8];
    CMatrix localToWorld;
    CMatrix worldToCamera;
    CMatrix cameraToClip;
    CMatrix worldToClip;
    int perspective;
    int worldToCameraValid;
    int cameraToClipValid;
    int worldToClipValid;
    int field_160; // Both projection setters write 1; broader meaning unproven.
    unsigned char unknown164[12];
    CFrustum frustum;
    BSObject *script; // +0x2b0
    unsigned char unknown_2b4[0x2c0 - 0x2b4]; // End of the screen and player camera slots.
    virtual ~CCamera();
    static void InitClass();
    static void ShutdownClass();
    void AttemptUpdate(float);
    void BeginUpdate(float);
    void Pitch(float);
    void Roll(float);
    void Yaw(float);
    void CommitUpdate();
    void Draw(CDrawContext &);
    unsigned int IsDrawEnabled() const;
    int IsVisible(CDrawContext &) const;
    int IsPointVisible(const CVector3 &, CDrawContext &) const;
    void GetTMLocalToWorld(CMatrix &) const;
    void GetPosition(CVector3 &) const;
    void GetRightward(CVector3 &) const;
    void GetForward(CVector3 &) const;
    void GetUpward(CVector3 &) const;
    void PreTransform(const CMatrix &);
    void Reset();
    void Transform(const CMatrix &);
    void SetTMLocalToWorld(const CMatrix &);
    void SetPosition(const CVector3 &);
    void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &);
    void Move(const CVector3 &);
    void Rotate(const CVector3 &, float);
    void Orthonormalize();
    static const float ASPECT_4x3;
    void SetPerspective(float, float);
    void SetOrthographic(float, float);
    float GetHFOV() const;
    float GetVFOV() const;
    void UpdateCameraToClip();
    void UpdateWorldToCamera();
    void UpdateWorldToClip();
};
typedef char CameraStorageSizeCheck[sizeof(CCamera) == 0x2c0 ? 1 : -1];
// Original storage (0x2c0 bytes); this declaration does not allocate it.
extern CCamera g_camera;
#endif
