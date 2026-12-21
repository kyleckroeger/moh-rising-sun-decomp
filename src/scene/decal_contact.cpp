// AI-assisted partial GR8E69 reconstruction. See docs/Rendering.md.
#ifdef DECOMP_COMPARE
#include "DecalStorage.h"
#include "Volume.h"
#include "CMatrix.h"

float MathFunRandomRealSigned(float, float);
float MathFunRandomReal(float, float);

struct DecalFrame : CMatrix {
    DecalFrame() {
        if (!s_ClassInit) {
            InitClass();
        }
    }
};

static inline CVector3 Cross(const CVector3 &a, const CVector3 &b) {
    return CVector3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline void Vertex(COORD3 &v, float x, float y) {
    v.x = x;
    v.y = y;
    v.z = 0.005f;
}
static inline void ToWorld(COORD3 &point, const CMatrix &frame) {
    CVector3 in(point.x, point.y, point.z);
    CVector3 out;
    out.Set(in.x * frame.row[0].x + in.y * frame.row[1].x + in.z * frame.row[2].x + frame.row[3].x,
            in.x * frame.row[0].y + in.y * frame.row[1].y + in.z * frame.row[2].y + frame.row[3].y,
            in.x * frame.row[0].z + in.y * frame.row[1].z + in.z * frame.row[2].z + frame.row[3].z);
    point.x = out.x;
    point.y = out.y;
    point.z = out.z;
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
        normal.x = -normal.x;
        normal.y = -normal.y;
        normal.z = -normal.z;
    }
    CVector3 right, front, axis;
    if (!(__builtin_fabsf(normal.z) >= __builtin_fabsf(normal.x))) {
        axis.Set(0, 0, -1);
    } else {
        axis.Set(-1, 0, 0);
    }
    front = Cross(normal, axis);
    right = Cross(front, normal);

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
    width *= scale;
    height *= scale;
    Vertex(decal.vertices[0], -width, height);
    Vertex(decal.vertices[2], width, height);
    Vertex(decal.vertices[3], width, -height);
    Vertex(decal.vertices[1], -width, -height);
    ToWorld(decal.vertices[0], frame);
    ToWorld(decal.vertices[2], frame);
    ToWorld(decal.vertices[3], frame);
    ToWorld(decal.vertices[1], frame);
}

#endif
