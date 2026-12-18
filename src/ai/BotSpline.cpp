// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

void CSplinePath::SplineSetup(CVector3 &start, CVector3 &end, CAreaSearchNode *first) {
    CAreaSearchNode *next = (CAreaSearchNode *)first->GetNextElement();
    control[0] = start;
    control[1] = start;
    control[2] = first->position;
    if (next)
        control[3] = next->position;
    else
        control[3] = end;
    destination = end;
    sampleIndex = 0;
    sampleCount = 0;
}

void DebugMsg(const char *, ...);

void CSplinePath::AddSplinePoint(CAreaSearchNode *node, CAreaPathNode *area) {
    CVector3 point;
    if (!node) {
        point = destination;
    } else {
        CAreaSearchNode *next = (CAreaSearchNode *)node->GetNextElement();
        if (!next)
            point = destination;
        else
            point = next->position;
    }
    for (int i = 0; i < 3; ++i)
        control[i] = control[i + 1];
    control[3] = point;
    if (control[1].x == control[2].x && control[1].y == control[2].y) {
        DebugMsg("Still a DuplicatePoint!\n");
        sampleCount = 0;
    } else {
        CAreaPathNode *other = area;
        if (node && node->freeLink)
            other = AIPathFinding::GetPathNodeByIndex(node->freeLink->field0e);
        CalcSplinePoints(area, other);
    }
    sampleIndex = 0;
}

static inline void Sum(CVector3 &v, const CVector3 &a, const CVector3 &b,
                       const CVector3 &c, const CVector3 &d) {
    v.x = a.x + b.x + c.x + d.x;
    v.y = a.y + b.y + c.y + d.y;
    v.z = a.z + b.z + c.z + d.z;
}

extern "C" float sqrtf(float);
bool ClipLineToBorderEdge(CAreaPathNode *, CVector3 &, CVector3 &, CAreaPathNode **);

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Scale(CVector3 &out, const CVector3 &v, float factor) {
    out.x = v.x * factor;
    out.y = v.y * factor;
    out.z = v.z * factor;
}

static inline float Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
    return length;
}

void CSplinePath::CalcSplinePoints(CAreaPathNode *from, CAreaPathNode *to) {
    static float MAX_CURVE_SCALE = 5.0f;
    static float CURVE_FACTOR = 0.33f;
    static float STEP_FACTOR = 1.0f;
    CVector3 incoming, span, reverse;
    Subtract(incoming, control[1], control[0]);
    Subtract(span, control[2], control[1]);
    Subtract(reverse, control[2], control[3]);
    Normalize(incoming);
    float length = Normalize(span);
    Normalize(reverse);
    sampleCount = (int)(length * STEP_FACTOR);
    if (sampleCount > 10)
        sampleCount = 10;
    float scale = length * CURVE_FACTOR;
    if (!(scale <= MAX_CURVE_SCALE))
        scale = MAX_CURVE_SCALE;
    CVector3 first, last;
    Add(first, incoming, span);
    first *= scale;
    Add(handles[0], control[1], first);
    CAreaPathNode *areaA = 0;
    CAreaPathNode *areaB = 0;
    if (from)
        ClipLineToBorderEdge(from, control[1], handles[0], &areaA);
    span.x = -span.x;
    span.y = -span.y;
    span.z = -span.z;
    Add(last, span, reverse);
    last *= scale;
    Add(handles[1], control[2], last);
    if (to)
        ClipLineToBorderEdge(to, control[2], handles[1], &areaB);
    if (ClipLineToBorderEdge(areaA, handles[0], handles[1], &areaB))
        sampleCount = 0;
    for (unsigned int i = 0; i < sampleCount; ++i) {
        float t = (i + 1.0f) / (sampleCount + 1.0f);
        float t2 = t * t;
        float t3 = t2 * t;
        CVector3 a, b, c, d;
        float weight;
        weight = 1.0f - 3.0f * t + 3.0f * t2 - t3;
        Scale(a, control[1], weight);
        weight = 3.0f * t - 6.0f * t2 + 3.0f * t3;
        Scale(b, handles[0], weight);
        weight = 3.0f * t2 - 3.0f * t3;
        Scale(c, handles[1], weight);
        Scale(d, control[2], t3);
        Sum(samples[i], a, b, c, d);
    }
    Subtract(direction, control[2], control[1]);
    Normalize(direction);
    int clipped = 0;
    CAreaPathNode *next = 0;
    CAreaPathNode *current = from;
    if (sampleCount) {
        for (unsigned int i = 0; i < sampleCount + 1; ++i) {
            CVector3 a, b;
            if (i == 0)
                a = control[1];
            else
                a = samples[i - 1];
            if (i == sampleCount)
                b = control[2];
            else
                b = samples[i];
            if (ClipLineToBorderEdge(current, a, b, &next)) {
                clipped = 1;
                break;
            }
            current = next;
        }
    }
    if (clipped)
        sampleCount = 0;
}

static inline float Projection(const CVector3 &delta, const CVector3 &direction) {
    return delta.x * direction.x + delta.y * direction.y;
}

void CSplinePath::GetTargetPos(const CVector3 &position, CVector3 &target) {
    if (!sampleCount || sampleIndex >= sampleCount)
        return;
    {
        CVector3 delta;
        const CVector3 &sample = samples[sampleIndex];
        Subtract(delta, sample, position);
        if (!(Projection(delta, direction) >= 0.1f))
            ++sampleIndex;
    }
    if (sampleIndex < sampleCount)
        target = samples[sampleIndex];
    else
        target = control[2];
}
