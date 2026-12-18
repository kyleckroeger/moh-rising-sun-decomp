// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngMath.h"
#include "FEColor.h"

// Accessed prefix follows FEObjData and the four texture coordinates
// used by RenderImage. The empty constructor loop has four iterations.
struct ImageDataView {
    FEColor color;
    FEVector3 pivot, position;
    struct Rotation {
        float x, y, z, w;
        Rotation() : x(0), y(0), z(0), w(1) {}
    } rotation;
    FEVector3 scale;
    float u0, v0, u1, v1;
    ImageDataView() : pivot(0, 0, 0), position(0, 0, 0), scale(0, 0, 0) {
        u0 = v0 = 0.0f;
        u1 = v1 = 0.0f;
    }
};

struct FEColoredImageData : ImageDataView {
    FEColor corners[4];
    FEColoredImageData();
};

FEColoredImageData::FEColoredImageData() {}
