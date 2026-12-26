// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "profile.h"
#include <vector>
#include "BasisRotation.h"
#include "MatrixProduct.h"

class MaterialAnim {
  public:
    void Update(float);
    float rate;
    int mode, reverse;
    float frame;
    unsigned int updateFrame;
    _STL::vector<CMatrix *> *bindings;
    int part, group, index, count;
    struct Key {
        float u, v, scaleU, scaleV, x, y, z;
    } entries[1];
};
static inline void PostMultiply(CMatrix &a, const CMatrix &b) {
    CMatrix::s_TempMat = a;
    a.Multiply(CMatrix::s_TempMat, b);
}

void MaterialAnim::Update(float elapsed) {
    elapsed *= rate * 0.5f;
    int a = 0, b = 0;
    float t = 0.0f;
    switch (mode) {
    case 3:
        break;
    case 1:
        frame += elapsed;
        if (!(frame <= count - 1)) {
            frame = 0.0f;
        }
        a = b = (int)frame;
        if (a != frame) {
            t = frame - a;
            ++b;
        }
        break;
    case 2:
        if (!reverse) {
            frame += elapsed;
            if (!(frame <= count - 1)) {
                reverse = 1;
                frame = count - 1;
                a = b = (int)frame;
            } else {
                a = b = (int)frame;
                if (a != frame) {
                    t = frame - a;
                    ++b;
                }
            }
        } else {
            frame -= elapsed;
            if (!(frame >= 0.0f)) {
                reverse = 0;
                frame = 0.0f;
                a = b = 0;
            } else {
                a = b = (int)frame;
                if (a != frame) {
                    ++a;
                    t = a - frame;
                }
            }
        }
        break;
    }
    if (bindings->size()) {
        float u = entries[a].u;
        float v = entries[a].v;
        float scaleU = entries[a].scaleU;
        float scaleV = entries[a].scaleV;
        float x = entries[a].x;
        float y = entries[a].y;
        float z = entries[a].z;
        if (a != b) {
            u += t * (entries[b].u - u);
            v += t * (entries[b].v - v);
            scaleU += t * (entries[b].scaleU - scaleU);
            scaleV += t * (entries[b].scaleV - scaleV);
            x += t * (entries[b].x - x);
            y += t * (entries[b].y - y);
            z += t * (entries[b].z - z);
        }

        CMatrix rot, scale, trans;
        rot.BuildRotZ(z);
        RotateRoll(rot, y);
        RotatePitch(rot, x);
        scale.BuildScale(CVector3(scaleU, scaleV, 1.0f));
        trans.BuildTrans(CVector3(u, v, 0.0f));

        // Pivot scale and rotation about the half-unit point before applying the UV offset.
        CMatrix result, shift;
        shift.BuildTrans(CVector3(-0.5f, -0.5f, -0.5f));
        MultiplyRows(result.row, shift, scale);
        PostMultiply(result, rot);
        shift.BuildTrans(CVector3(0.5f, 0.5f, 0.5f));
        PostMultiply(result, shift);
        CMatrix::s_TempMat = result;
        result.Multiply(trans, CMatrix::s_TempMat);
        for (_STL::vector<CMatrix *>::iterator it = bindings->begin(), end = bindings->end(); it != end;
             ++it) {
            **it = result;
        }
    }
}
