// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#ifndef GAME_CAIAREA_PATH_FINDING_H
#define GAME_CAIAREA_PATH_FINDING_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "AreaPathNode.h"
#include "CAILocomotion.h"
#include "CSplinePath.h"
#include "LinkedList.h"
class CAIObject;
class CAreaSearchNodeQueue;
class TriggerObject;
struct JumpData;

// Original enum tag; its members are unknown.
enum EAStarDestinationInfo { AStarDestinationUnknown = 0 };

class CAreaSearchNodeList : public CLinkedList {
  public:
    CAreaSearchNodeList();
    ~CAreaSearchNodeList();
    void DeleteOptimizedNodes();
};

// Member offsets come from the path walk functions; the names are inferred.
class CAIAreaPathFinding : public IAILocomotionMethod {
  public:
    static void ResetAStarVolumes();
    CAIAreaPathFinding(CAIPhysics *, CAILocomotion *, BSObject *);
    int positionValid;        // +0x04; set with onNetwork by Update.
    CAreaPathNode *startNode; // +0x08
    int walkPending;          // +0x0c; name inferred, a new follow path waits for it to clear.
    struct JumpData *pendingJump; // +0x10
    CAreaPathNode *currentNode; // +0x14
    CSplinePath *spline;      // +0x18
    CAIPhysics *physics;      // +0x1c
    CAILocomotion *locomotion; // +0x20
    BSObject *scriptObject;   // +0x24
    int onNetwork;            // +0x28
    int currentVolume;        // +0x2c
    int volumeCount;          // +0x30
    unsigned char unknown34[0x40 - 0x34];
    CVector3 closestPosition; // +0x40
    CAIObject *targetObject;  // +0x50
    unsigned char unknown54[0x60 - 0x54];
    CVector3 requestedPosition; // +0x60, before projecting to the network
    CVector3 destination;     // +0x70
    CAreaPathNode *goalNode;   // +0x80
    CLinkedListElement *currentPathNode; // +0x84
    CAreaSearchNodeList solutionPath; // +0x88
    float commitTime;         // +0x94
    int pathFinished;         // +0x98
    float bestDistanceSquared; // +0x9c
    int stalledChecks;         // +0xa0
    int followLink;            // +0xa4
    TriggerObject *linkStart;  // +0xa8
    TriggerObject *linkEnd;    // +0xac
    CAreaPathNode *lastArea; // +0xb0
    int walkPhase;            // +0xb4
    EAStarDestinationInfo destinationInfo; // +0xb8
    unsigned char unknownbc[4];
    CAreaSearchNode *AddChildNode(CAreaSearchNode *, CAreaPathNode *, const CAreaPathNode *,
                                  CAreaSearchNodeQueue &, CAreaSearchNodeList &, const CVector3 &, const CVector3 &);
    CAreaSearchNode *AddChildrenToSearchNodeQueue(CAreaSearchNode *, const CAreaPathNode *, CAreaSearchNodeQueue &,
                                                 CAreaSearchNodeList &, const CVector3 &, const CVector3 &);
    int ComputeAStarPath(CAreaPathNode *, const CAreaPathNode *, float, CAreaSearchNodeQueue &,
                         CAreaSearchNodeList &, const CVector3 &, const CVector3 &);
    void OptimizePath(CAreaSearchNode *, CAreaSearchNodeList &);
    CAreaSearchNode *GetSearchNode(CAreaPathNode *, CAreaPathNode *, const CVector3 &, const CVector3 &);
    int SetupBotAStarPathWalk(const CVector3 &, const CVector3 &, bool);
    int SetupBotAStarPathWalk(const CVector3 &, CAreaPathNode *);
    int SetupAStarPathWalk(const CVector3 &, const CVector3 &, bool, EAStarDestinationInfo);
    void SkipCurrentNode();
    int FindDestinationOnNetwork(const CVector3 &, CVector3 *, CAreaPathNode *, CAreaPathNode *&);
    void SetupAStarPathWalkCommit();
    void TrimSolutionNodeQueue(CAreaSearchNode *, CAreaSearchNodeList &);
    void TeleportToNextPositionOnPath();
    int GetNextWalkToPos(CVector3 &);
    void ClearSearchNodeQueue(CAreaSearchNodeQueue &);
    void ClearSearchNodeList(CAreaSearchNodeList &);
    void CleanupAStarPathWalk();
    void StopAStarPathWalk();
    float PathDistance() const;
    void UpdateOffAStarPosition();
    int StartAStarPathWalk(BSObject *, EAStarDestinationInfo);
    int StartAStarPathWalk(CAIObject *, EAStarDestinationInfo);
    int StartAStarPathWalk(EAStarDestinationInfo);
    void EnterAStarVolume(int);
    void GetClosestPositionOnAStar(CVector3 *) const;
    void FinishPath();
    virtual int GetWalkType();
    virtual void StopWalk();
    static unsigned char WhichNetwork(const CVector3 &);
    static void RegisterAStarVolume(TriggerObject *, int);
    static void RegisterAStarLinkPoint(TriggerObject *, int, int, int);
    void ExitAStarVolume(int);
    void RetryPath(const CVector3 &, const CVector3 &);
    void UpdateAStarPathWalk();
    void WalkAStarPath();
    bool SetupAStarPathWalkForPatrol(const CVector3 &);
    void RemovePointersTo(CAIObject *);
    CAreaPathNode *GreedySearchAwayFromPoint(const CVector3 &, float, bool);
    void Update();
};

#endif
