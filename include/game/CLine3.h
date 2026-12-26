#ifndef GAME_CLINE3_H
#define GAME_CLINE3_H

// AI-assisted storage view; see docs/Geometry.md. This observed 64-byte prefix
// does not establish the full historical class or allocation size.
#include "CVector3.h"
extern "C" float sqrtf(float);

// Descriptive inline helper; no original function name or boundary is claimed.
static inline float LineVectorSquared(const CVector3& v) {
    float sum = v.x * v.x + v.y * v.y;
    sum += v.z * v.z;
    return sum;
}

class CLine3 {
public:
    CVector3 start, end, direction;
    mutable float length, lengthSquared;
    mutable int lengthValid, lengthSquaredValid;

    // Local name for the cache behavior inlined into the original callers.
    float CachedLengthSquared() const {
        if (!lengthSquaredValid) {
            lengthSquared = LineVectorSquared(direction);
            lengthSquaredValid = 1;
        }
        return lengthSquared;
    }

    // Local name for the length cache inlined into the original callers.
    float CachedLength() const {
        if (!lengthValid) {
            length = sqrtf(GetLengthSquared());
            lengthValid = 1;
        }
        return length;
    }

    CLine3() {}
    CLine3(const CVector3 &a, const CVector3 &b) { Set(a, b); }
    CLine3(const CLine3 &o)
        : start(o.start), end(o.end), direction(o.direction), length(o.length), lengthSquared(o.lengthSquared),
          lengthValid(o.lengthValid), lengthSquaredValid(o.lengthSquaredValid) {}
    // Inline assignment; the original copies guard against self-assignment.
    CLine3 &operator=(const CLine3 &o) {
        if (&o != this) {
            start = o.start;
            end = o.end;
            direction = o.direction;
            length = o.length;
            lengthSquared = o.lengthSquared;
            lengthValid = o.lengthValid;
            lengthSquaredValid = o.lengthSquaredValid;
        }
        return *this;
    }
    const CVector3 &GetStart() const { return start; }
    const CVector3 &GetEnd() const { return end; }

    float GetLengthSquared() const;
    int IsDegenerate() const;
    void Set(const CVector3&, const CVector3&);
    void GetProjection(const CVector3&, CVector3&, float&) const;
    // Returns the parallel-test flag in r3; the distance uses the optional output.
    bool GetSquaredDistanceBetweenSegments(const CLine3 &, float &, float &, float *) const;
};

#ifdef GAME_WHOLE_FILE
// Defined after the class, so that the constructor above still calls it: every file that builds a line emits a weak
// copy, whose 1.0f stays in the file's pool. The linker kept Bot_Object.cpp's. GetLengthSquared is like it, and cdbgeom.cpp's
// copy stayed.
static inline void SubtractComponents(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}
inline float CLine3::GetLengthSquared() const { return CachedLengthSquared(); }
inline void CLine3::Set(const CVector3 &a, const CVector3 &b) {
    start = a;
    end = b;
    SubtractComponents(direction, end, start);
    lengthValid = 0;
    lengthSquaredValid = 0;
}
#endif

#endif
