// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "profile.h"
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "SceneNode.h"
#include <list>

typedef _STL::list<CCoverPoint *> CoverPointList;
extern CoverPointList g_Coverpoints;
extern CoverPointList::iterator g_CoverpointsOutOfAreaIterator;
extern int g_CoverpointsOutOfAreaValid;
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;

void CCoverpointBehavior::UpdateCoverpointsOutOfArea(const ISceneNode *node) {
    CVector3 origin;
    node->GetPosition(origin);
    if (!g_CoverpointsOutOfAreaValid) {
        g_CoverpointsOutOfAreaIterator = g_Coverpoints.begin();
        g_CoverpointsOutOfAreaValid = 1;
    }
    int count = 4;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer)
        count = 2;
    for (int i = 0; i < count; ++i) {
        if (g_CoverpointsOutOfAreaIterator == g_Coverpoints.end()) {
            g_CoverpointsOutOfAreaIterator = g_Coverpoints.begin();
        } else {
            CCoverPoint *point = *g_CoverpointsOutOfAreaIterator;
            CVector3 position;
            point->FixHeight();
            ((TriggerObject *)point)->GetPosition(position);
            if (!(position.DistanceSquared(origin) <= 10000.0f))
                point->SetOutOfArea(true);
            else
                point->SetOutOfArea(false);
            g_CoverpointsOutOfAreaIterator++;
        }
    }
}
