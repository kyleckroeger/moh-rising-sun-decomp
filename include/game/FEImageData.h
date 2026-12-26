// The animated data of FEng's image objects, laid out as FEObjData with the texture coordinates after it. The class
// name FEColoredImageData and its constructor come from the symbols, the base and the members from the code.
#ifndef GAME_FE_IMAGE_DATA_H
#define GAME_FE_IMAGE_DATA_H
#include "FEngMath.h"
#include "FEColor.h"

struct FEImageData {
    FEColor color;
    FEVector3 pivot, position;
    struct Rotation {
        float x, y, z, w;
        Rotation() : x(0), y(0), z(0), w(1) {}
    } rotation;
    FEVector3 scale;
    float u0, v0, u1, v1;
    FEImageData() : pivot(0, 0, 0), position(0, 0, 0), scale(0, 0, 0) {
        u0 = v0 = 0.0f;
        u1 = v1 = 0.0f;
    }
};

struct FEColoredImageData : FEImageData {
    FEColor corners[4];
    FEColoredImageData();
};
#endif
