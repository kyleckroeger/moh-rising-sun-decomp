// AI-assisted reconstruction from GR8E69. A fragment of the original AIAreaPathFinding.cpp;
// method names come from the symbol table, member names are inferred. See docs/Behaviors.md.
#include "AIPathSearch.h"
#include "ScriptTimers.h"

void CAIAreaPathFinding::StopAStarPathWalk() {
    startNode = 0;
    goalNode = 0;
    currentPathNode = 0;
    locomotion->ClearWalkType();
    linkEnd = 0;
    linkStart = 0;
    followLink = 0;
    locomotion->teleportPending = 0;
    CleanupAStarPathWalk();
}

void CAIAreaPathFinding::RemovePointersTo(CAIObject *object) {
    if (targetObject == object) {
        BSObjectTriggerEvent(scriptObject, 66, 0, 0, true);
        StopAStarPathWalk();
        targetObject = 0;
    }
}
