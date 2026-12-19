// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#if defined(DECOMP_COMPARE)
#include "Proximity.h"
#include "CQuaternion.h"

static inline CMatrix *InitLocalMatrix(CMatrix *matrix) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return matrix;
}

static inline void Difference(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline float Projection(const CVector3 &axis, const CVector3 &delta) {
    return axis.x * delta.x + axis.y * delta.y + axis.z * delta.z;
}

static inline float HalfExtent(float value) {
    float extent = -value;
    if (!(extent >= value))
        extent = value;
    return extent;
}

static inline int InsideBox(const CVector3 &point, const CMatrix &matrix,
                            float width, float depth, float height) {
    float x = HalfExtent(width);
    float y = HalfExtent(depth);
    float z = HalfExtent(height);
    CVector3 center, delta, local;
    center = matrix.GetPos();
    Difference(delta, point, center);
    local.Set(Projection(matrix.GetRight(), delta),
              Projection(matrix.GetFront(), delta),
              Projection(matrix.GetUp(), delta));
    if (local.x > x || local.x < -x || local.y > y || local.y < -y ||
        local.z > z || local.z < -z)
        return 0;
    return 1;
}

int IsPointInTrigger(const CVector3 &point, const MOH_core_Struct *data) {
    const xyzProperty_Struct *property = (const xyzProperty_Struct *)data;
    CVector3 center;
    center.Set(property->field10, property->field14, property->field18);
    switch (data->field2c) {
    case 0: {
        CVector3 delta;
        Difference(delta, point, center);
        float radius = data->field2e * 0.0625f;
        return delta.LengthSquared() <= radius * radius;
    }
    case 1: {
        float radius = data->field2e * 0.0625f;
        float bottom = data->field32 * 0.0625f;
        float top = data->field30 * 0.0625f;
        CVector3 delta;
        Difference(delta, point, center);
        if (delta.LengthSquaredXY() > radius * radius)
            return 0;
        return !(delta.z > top) && delta.z >= bottom;
    }
    case 2: {
        CVector3 position;
        CMatrix matrix;
        CMatrix *m = InitLocalMatrix(&matrix);
        ((const CQuaternion *)&property->field1c)->GetMatrix(*m);
        position.Set(property->field10, property->field14, property->field18);
        m->SetPos(position);
        float x = data->field2e * 0.0625f;
        // This path deliberately reads +0x32 before +0x30.
        float y = data->field32 * 0.0625f;
        float z = data->field30 * 0.0625f;
        return InsideBox(point, *m, x, y, z);
    }
    }
    return 0;
}

int IsPointInFlexTrigger(const CVector3 &point, FlexProp *prop) {
    static int volume_type_offset = prop->GetFieldOffset(GetStringCRC("VolumeType"));
    static int radius_offset = prop->GetFieldOffset(GetStringCRC("Radius"));
    static int cylinder_bottom_offset = prop->GetFieldOffset(GetStringCRC("CylinderBottom"));
    static int cylinder_top_offset = prop->GetFieldOffset(GetStringCRC("CylinderTop"));
    static int box_x_offset = prop->GetFieldOffset(GetStringCRC("BoxX"));
    static int box_y_offset = prop->GetFieldOffset(GetStringCRC("BoxY"));
    static int box_z_offset = prop->GetFieldOffset(GetStringCRC("BoxZ"));
    int type = *(int *)prop->GetData(volume_type_offset);
    CVector3 center;
    prop->GetPosition(center);
    if (type == 0) {
        float radius = *(float *)prop->GetData(radius_offset);
        CVector3 delta;
        Difference(delta, point, center);
        return delta.LengthSquared() <= radius * radius;
    }
    if (type == 1) {
        float radius = *(float *)prop->GetData(radius_offset);
        float bottom = *(float *)prop->GetData(cylinder_bottom_offset);
        float top = *(float *)prop->GetData(cylinder_top_offset);
        CVector3 delta;
        Difference(delta, point, center);
        if (delta.LengthSquaredXY() > radius * radius)
            return 0;
        return !(delta.z > top) && delta.z >= bottom;
    }
    if (type == 2) {
        CMatrix matrix;
        CMatrix *m = InitLocalMatrix(&matrix);
        prop->GetMatrix(*m);
        float x = *(float *)prop->GetData(box_x_offset);
        float y = *(float *)prop->GetData(box_y_offset);
        float z = *(float *)prop->GetData(box_z_offset);
        return InsideBox(point, *m, x, y, z);
    }
    return 0;
}
#endif
