// AI-assisted GR8E69 constructor view. See docs/research/animation-render-tails.md.
// Camera.h provides the gameplay view. The copy and default matrix construction
// operations are local to this fragment.
#ifndef GAME_CAMERA_CONSTRUCTION_H
#define GAME_CAMERA_CONSTRUCTION_H
#pragma interface
#include "MovingNodeConstruction.h"
#include "Frustum.h"

struct BSObject;
class CCamera : public IMovingSceneNode {
  public:
#ifdef GAME_WHOLE_FILE
    typedef CMatrix Matrix;
#else
    struct Matrix : CMatrix {
        // Inferred: one constructor with a flag; the two transforms start as the identity.
        Matrix(bool identity = false) { if (!s_ClassInit) InitClass(); if (identity) GetSlot(0); }
        Matrix(const Matrix &other) { CMatrix::operator=(other); }
    };
#endif
    CCamera()
        : nearClip(0.001f), farClip(1000.0f), projectionX(0.5f), projectionY(0.5f), localToWorld(true), worldToCamera(true),
          worldToCameraValid(1), cameraToClipValid(0), worldToClipValid(0), field_160(1), script(0) {}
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
