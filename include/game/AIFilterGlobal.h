#ifndef GAME_AI_FILTER_GLOBAL_H
#define GAME_AI_FILTER_GLOBAL_H
#include "BPD.h"
class CAISplinePathManager;
class CAISplinePath;
// AI-assisted prefix through +0x13. The original singleton has additional
// storage; this is not an allocation type. See docs/Paths.md.
class IVolume;
class ISceneNode;
class CVector3;
class CAIFilterObject;
class CAIFilterGlobal {
public:
    static float s_rNextSoundPropagateTime; // Known only from the name of the file's startup function.
    unsigned int frameCount;
    float time; // Accumulated delta / 60; not a wall-clock timestamp.
    unsigned char unknown08[4];
    CAISplinePathManager *splineManager;
    unsigned int field10; // Constructor writes 0x2400; purpose not established.
    CAIFilterGlobal();
    void UpdateFromGlobals(float);
    void UpdateToGlobals();
    void EnableAllAStarPathNodes();
    static int CheckVisionLineToEnvironment(const CVector3 &, const CVector3 &, ISceneNode *, ISceneNode *);
    static int CheckCollisionLineToEnvironment(const CVector3 &, const CVector3 &, ISceneNode *, ISceneNode *);
    static float GetCollisionDistLineToEnvironment(const CVector3 &, const CVector3 &, CAIFilterObject *, float);
    void DisableCollidingAStarPathNodes(const IVolume *);
    void CreateSplinePathManager(void *, BPDPolyPath *, int);
    void ResetSplinePathManager(void *, BPDPolyPath *, int);
    void ShutdownSplinePathManager();
    CAISplinePath *GetSplinePath(unsigned int, bool) const;
};
extern CAIFilterGlobal g_aigAIFilterGlobalObject;
#endif
