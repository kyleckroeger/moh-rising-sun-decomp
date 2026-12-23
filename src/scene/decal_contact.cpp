// AI-assisted partial GR8E69 reconstruction. See docs/Rendering.md.
#include "DecalStorage.h"
#include "Volume.h"
#include "CMatrix.h"
#include "CollisionProjection.h"
#include "CollisionVector.h"

float MathFunRandomRealSigned(float, float);
float MathFunRandomReal(float, float);

struct DecalFrame : CMatrix {
    DecalFrame() {
        if (!s_ClassInit) {
            InitClass();
        }
    }
};

// Helper names are inferred.
static inline void Negate(CVector3 &v) {
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
}
static inline void SetCoord(COORD3 &v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

void CDecalManager::InitDecalFromCollision(Decal &decal, const SClsnContact *contact, bool reverse) {
    TLTResourceEntry **data = decal.set->resource->data;
    float width = data[2]->scalar;
    float height = data[3]->scalar;
    float minimum = data[4]->scalar;
    float maximum = data[5]->scalar;
    float angle = data[6]->scalar;
    if (!(width > 0.0f)) {
        width = 1.0f;
    }
    if (!(height > 0.0f)) {
        height = 1.0f;
    }
    if (!(minimum > 0.0f)) {
        minimum = 1.0f;
    }
    if (!(maximum > 0.0f)) {
        maximum = 1.0f;
    }

    CVector3 normal(contact->normal);
    if (reverse) {
        Negate(normal);
    }
    CVector3 right, front;
    if (!((float)fabs(Component(normal, 2)) >= (float)fabs(Component(normal, 0)))) {
        CVector3 axis(0, 0, -1);
        CrossProduct(front, normal, axis);
        CrossProduct(right, front, normal);
    } else {
        CVector3 axis(-1, 0, 0);
        CrossProduct(front, normal, axis);
        CrossProduct(right, front, normal);
    }

    DecalFrame frame, spin;
    frame.SetRight(right);
    frame.SetFront(front);
    frame.SetUp(normal);
    frame.SetPos(contact->position);
    spin.BuildRotZ(MathFunRandomRealSigned(-angle, angle));
    CMatrix::s_TempMat = frame;
    frame.Multiply(spin, CMatrix::s_TempMat);

    // The stored corners follow the original strip layout. Submission uses 0, 2, 3, 1.
    float scale = MathFunRandomReal(minimum, maximum);
    float w = width * scale;
    float h = height * scale;
    SetCoord(decal.vertices[0], -w, h, 0.005f);
    SetCoord(decal.vertices[2], w, h, 0.005f);
    SetCoord(decal.vertices[3], w, -h, 0.005f);
    SetCoord(decal.vertices[1], -w, -h, 0.005f);
    CVector3 in, out;
    in.Set(decal.vertices[0].x, decal.vertices[0].y, decal.vertices[0].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[0], out.x, out.y, out.z);
    in.Set(decal.vertices[2].x, decal.vertices[2].y, decal.vertices[2].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[2], out.x, out.y, out.z);
    in.Set(decal.vertices[3].x, decal.vertices[3].y, decal.vertices[3].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[3], out.x, out.y, out.z);
    in.Set(decal.vertices[1].x, decal.vertices[1].y, decal.vertices[1].z);
    CollisionViewPoint(out, frame, in);
    SetCoord(decal.vertices[1], out.x, out.y, out.z);
}
