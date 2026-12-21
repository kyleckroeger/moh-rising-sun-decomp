// AI-assisted GR8E69 constructor view. See docs/research/animation-render-tails.md.
// Camera.h provides the gameplay view. The copy and default matrix construction
// operations are local to this fragment.
#ifndef GAME_CAMERA_CONSTRUCTION_H
#define GAME_CAMERA_CONSTRUCTION_H
#pragma interface
#include "MovingNodeStorage.h"
#include "Frustum.h"

struct BSObject;
class CCamera : public MovingNodeStorage {
  public:
    struct Matrix : CMatrix {
        Matrix() { if (!s_ClassInit) InitClass(); }
        Matrix(const Matrix &other) { CMatrix::operator=(other); }
    };
    CCamera(const CCamera &);
    virtual ~CCamera();

    float nearClip, farClip, projectionX, projectionY;
    unsigned char unknown_48[8];
    Matrix localToWorld, worldToCamera, cameraToClip, worldToClip;
    int perspective, worldToCameraValid, cameraToClipValid, worldToClipValid;
    int field_160;
    unsigned char unknown_164[12];
    CFrustum frustum;
    BSObject *script;
};
#endif
