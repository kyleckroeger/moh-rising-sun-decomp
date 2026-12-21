// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "profile.h"
#include <vector>
#include "MatrixProduct.h"

// Native GCC 2.95 string, retained before the numeric constants in this unit.
inline const char *std::bad_alloc::what() const throw() {
    return "bad_alloc";
}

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
static inline CMatrix &InitMatrix(CMatrix &matrix) {
    if (!CMatrix::s_ClassInit) {
        CMatrix::InitClass();
    }
    return matrix;
}

static inline void PostMultiply(CMatrix &a, const CMatrix &b) {
    CMatrix::s_TempMat = a;
    a.Multiply(CMatrix::s_TempMat, b);
}

static inline void CheckInit(const int &init) {
    if (!init) {
        CMatrix::InitClass();
    }
}

// As in BasisRotation.h, keep the position intact while rotating the basis.
// This unit builds the axis locally and binds its reference after the matrix.
static inline void RotateBasis(CMatrix &matrix, float ax, float ay, float az, float angle) {
    CVector3 v(ax, ay, az);
    CMatrix storage;
    CMatrix &rotation = storage;
    const CVector3 &axis = v;
    if (!CMatrix::s_ClassInit) {
        CMatrix::InitClass();
    }
    CVector3 saved = matrix.GetPos();
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(rotation, CMatrix::s_TempMat);
    matrix.SetPos(saved);
}

static inline void RotateRoll(CMatrix &m, float angle) {
    RotateBasis(m, 0, 1, 0, -angle);
}
static inline void RotatePitch(CMatrix &m, float angle) {
    RotateBasis(m, 1, 0, 0, -angle);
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

        CMatrix rotationStorage;
        CMatrix &rot = InitMatrix(rotationStorage);
        CMatrix scale;
        if (!CMatrix::s_ClassInit) {
            CMatrix::InitClass();
        }
        CMatrix trans;
        CheckInit(CMatrix::s_ClassInit);
        rot.BuildRotZ(z);
        RotateRoll(rot, y);
        RotatePitch(rot, x);
        scale.BuildScale(CVector3(scaleU, scaleV, 1.0f));
        trans.BuildTrans(CVector3(u, v, 0.0f));

        // Pivot scale and rotation about the half-unit point before applying the UV offset.
        CMatrix resultStorage;
        CMatrix &result = InitMatrix(resultStorage);
        CMatrix shiftStorage;
        CMatrix &shift = InitMatrix(shiftStorage);
        shift.BuildTrans(CVector3(-0.5f, -0.5f, -0.5f));
        MultiplyRows(resultStorage.row, shiftStorage, scale);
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
