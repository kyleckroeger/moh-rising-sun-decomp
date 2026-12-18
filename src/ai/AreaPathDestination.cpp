// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"
#include "TriggerObject.h"

void DebugMsg(const char *, ...);
int NetworksAreLinked(unsigned char, unsigned char);
int GetNextNetworkLink(const CVector3 &, unsigned char, unsigned char, TriggerObject **, TriggerObject **);

static const char differentNetwork[] __attribute__((section(".rodata.network"), aligned(4))) =
    "FinalDestinationOnNetwork: Couldn't walk to position as it is on a different network\n";
static const char missingNode[] __attribute__((section(".rodata.network"), aligned(4))) =
    "FindDestinationOnNetwork: Could not find closest path node to end pos (%f,%f,%f)\n";

static inline float Height(const CVector3 &v) { return v.z; }

int CAIAreaPathFinding::FindDestinationOnNetwork(const CVector3 &target, CVector3 *end,
                                                CAreaPathNode *start, CAreaPathNode *&goal) {
    CVector3 position = target;
    unsigned char from = start->network;
    unsigned char to = WhichNetwork(position);
    if (from != to) {
        DebugMsg(differentNetwork);
        if (!NetworksAreLinked(from, to))
            return -1;
        followLink = 1;
        GetNextNetworkLink(physics->position, from, to, &linkStart, &linkEnd);
        linkStart->GetPosition(*end);
        goal = AIPathFinding::GetClosestPathNode(*end, from);
        return 3;
    }
    goal = AIPathFinding::GetClosestPathNode(position, from);
    if (!goal) {
        DebugMsg(missingNode, position.x, position.y, Height(position));
        return -2;
    }
    bool border = goal->GetClosestPointOnBorder(position, *end);
    end->z = Height(position);
    if (end->DistanceSquaredXY(physics->position) < 0.25f)
        return -3;
    if (!border)
        return 1;
    return 2;
}
