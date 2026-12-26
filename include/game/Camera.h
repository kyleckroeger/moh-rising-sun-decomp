#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
// AI-assisted scoped reconstruction from GR8E69; see docs/Camera.md.
// Field names are descriptive. The camera slot occupies 0x2c0 bytes.
// Only the copy constructor is declared. Unnamed storage may belong to base classes.
#include "CMatrix.h"
#include "Frustum.h"
#ifdef GAME_WHOLE_FILE
#include "MovingSceneNode.h"
#else
#include "SceneNode.h"
#endif
struct BSObject;
class CCamera : public IMovingSceneNode {
public:
#ifdef GAME_PLAYER_CONSTRUCTOR // The fragment that builds a player needs matrices that run their class check.
    typedef CheckedMatrix Matrix;
#else
    typedef CMatrix Matrix;
#endif
#if defined(GAME_WHOLE_FILE) || defined(GAME_PLAYER_CONSTRUCTOR)
    // Inline: camera.cpp emits it with the class table, and its constants end that file's pool.
    CCamera()
        : nearClip(0.001f), farClip(1000.0f), projectionX(0.5f), projectionY(0.5f), localToWorld(1), worldToCamera(1),
          worldToCameraValid(1), cameraToClipValid(0), worldToClipValid(0), field_160(1), script(0) {}
#endif
#ifdef GAME_CAMERA_STAND_INS
    // Stand-ins. Two more 1.0f follow the constructor's constants, so the class had two more inlines, each probably
    // copying a vector. What they did is unknown. Only camera.cpp sees them: the compiler's register choice in
    // bsbifunc.cpp changes with the number of members, and with these two it no longer matches.
    CVector3 UnknownVector1() const { return localToWorld.GetPos(); }
    CVector3 UnknownVector2() const { return localToWorld.GetPos(); }
#endif
    CCamera(const CCamera &);
    float nearClip, farClip;
    float projectionX, projectionY;
    unsigned char unknown_48[8];
    Matrix localToWorld;
    Matrix worldToCamera;
    Matrix cameraToClip;
    Matrix worldToClip;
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
#ifdef GAME_WHOLE_FILE
    static const float ASPECT_16x9;
#endif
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
