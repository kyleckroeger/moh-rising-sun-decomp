// AI-assisted reconstruction from GR8E69; see docs/Paths.md.
#ifndef GAME_AI_SPLINE_PATH_H
#define GAME_AI_SPLINE_PATH_H
#include "AIFilterGlobal.h"
#include "BPD.h"
#include "AIMovement.h"
#include "CAIAreaPathFinding.h"
#include "CAISplinePathModule.h"
class CAISplinePathManager;

// Eighty-byte array stride, independently observed in generation/destruction.
// Coefficient names and parameterStep describe their observed use.
class CAISplinePathSegment {
  public:
    CAISplinePathSegment *next;
    float parameterStep;
    unsigned char unknown08[8];
    CVector3 cubic, quadratic, linear, constant;
    CAISplinePathSegment();
    ~CAISplinePathSegment();
    void Set(float, const CVector3 &, const CVector3 &, const CVector3 &, const CVector3 &);
    void Expand(float, CVector3 &);
    void ExpandDerivative(float, CVector3 &);
    void ExpandSecondDerivative(float, CVector3 &);
    float GetClosestParameter(float, const CVector3 &);
};
// The original array construction, destruction and lookup establish a 12-byte
// stride. Generation writes input point count minus one at +4; GetLastPoint
// indexes that entry and evaluates it at zero. Field names are descriptive.
class CAISplinePath {
  public:
    CAISplinePathSegment *segments;
    unsigned int lastSegment;
    unsigned int id;
    CAISplinePath();
    ~CAISplinePath();
    void GetLastPoint(CVector3 *);
    void GenerateTestSplinePath(const CAISplinePathManager &, unsigned int, const PropVec3 *, bool);
};
// Its allocation and six constructor stores establish 24 bytes. Buffer element
// types remain unspecified here; original spline math consumes them.
class CAISplinePathManager {
  public:
    unsigned int pathCount;
    CAISplinePath *paths;
    void *buffer08, *buffer0c, *buffer10, *buffer14;
    CAISplinePathManager(unsigned int);
    ~CAISplinePathManager();
    void AllocateGenerateBuffers();
    void FreeGenerateBuffers();
    void GenerateSplinePath(unsigned int, unsigned int, unsigned int, const PropVec3 *);
};

// Inline id lookup used by BIFunc_PlayerStartPath. A missing id yields the
// slot one past the last path, as in the original.
inline CAISplinePath *FindSplinePath(unsigned int id) {
    CAISplinePathManager *manager = g_aigAIFilterGlobalObject.splineManager;
    unsigned int i;
    for (i = 0; i < manager->pathCount; i++)
        if (manager->paths[i].id == id)
            break;
    return &manager->paths[i];
}

#endif
