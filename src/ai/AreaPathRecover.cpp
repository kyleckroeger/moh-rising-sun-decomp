// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

void CAIAreaPathFinding::UpdateOffAStarPosition() {
    if (lastArea && lastArea->ContainsPoint(physics->position)) {
        closestPosition = physics->position;
        return;
    }
    CAreaPathNode *area = AIPathFinding::GetClosestPathNode(physics->position, -1);
    if (!area || !area->ContainsPoint(physics->position)) {
        if (!lastArea)
            return;
        lastArea->GetClosestPointSquared(physics->position, &closestPosition);
        while (true) {
            area = lastArea->GetCloserLink(physics->position);
            if (!area)
                return;
            lastArea = area;
            lastArea->GetClosestPointSquared(physics->position, &closestPosition);
        }
    } else {
        closestPosition = physics->position;
        lastArea = area;
    }
}
