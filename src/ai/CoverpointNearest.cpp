// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "profile.h"
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "SceneNode.h"
#include <list>

typedef _STL::list<CCoverPoint *> CoverPointList;
extern CoverPointList g_Coverpoints;

CCoverPoint *GetClosestUsableCoverPoint(const CVector3 &origin, float limit, CAIObject *actor) {
    CVector3 point;
    unsigned char team = actor ? actor->team : 0;
    float best = limit;
    CCoverPoint *chosen = 0;
    CoverPointList::iterator it;
    for (it = g_Coverpoints.begin(); it != g_Coverpoints.end(); ++it) {
        CCoverPoint *cover = *it;
        unsigned char side = cover->Team();
        if (!cover->IsAvailable() || (side && side != team))
            continue;
        cover->GetModifiedPosition(point);
        if (!((CAISoldierObject *)actor)->activityZone.IsPointUsable(point))
            continue;
        if (CAIAreaPathFinding::WhichNetwork(point) != CAIAreaPathFinding::WhichNetwork(origin))
            continue;
        float distance = point.DistanceSquaredXY(origin);
        if (!(distance >= best) && !cover->IsBlocked(point)) {
            best = distance;
            chosen = cover;
        }
    }
    return chosen;
}
