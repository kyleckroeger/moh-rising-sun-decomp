// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original AIFilter.cpp; member names are descriptive.
#include "MechanicCollisionChecker.h"

int CAIFilterGlobal::CheckVisionLineToEnvironment(const CVector3 &start, const CVector3 &end, ISceneNode *skipA, ISceneNode *skipB) {
    CLine3 line;
    line.Set(start, end);
    CScene *scene = &g_scene;
    ISceneNode *world = (ISceneNode *)scene->world;
    CCollision collision;
    int result = 1;
    CVolFiber fiber(line);
    IVolume *volume = (IVolume *)world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    if (volume) {
        collision.lineTest = 0;
        result = volume->TestCollision(line, collision, false);
    }
    int hit = result != 1;
    if (!hit) {
        if (skipB) {
            MechanicCollisionChecker checker(fiber, -1.0f, skipA, skipB, 1, 1);
            hit = scene->VisitAllStaticObjects(checker);
        } else {
            MechanicCollisionChecker checker(fiber, -1.0f, skipA, 0, 1, 1);
            hit = scene->VisitAllStaticObjects(checker);
        }
    }
    return hit;
}

int CAIFilterGlobal::CheckCollisionLineToEnvironment(const CVector3 &start, const CVector3 &end, ISceneNode *skipA, ISceneNode *skipB) {
    CLine3 line;
    line.Set(start, end);
    CScene *scene = &g_scene;
    ISceneNode *world = (ISceneNode *)scene->world;
    CCollision collision;
    int result = 1;
    CVolFiber fiber(line);
    IVolume *volume = (IVolume *)world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    if (volume) {
        result = volume->TestCollision(fiber, collision, false);
    }
    int hit = result != 1;
    if (!hit) {
        if (skipB) {
            MechanicCollisionChecker checker(fiber, -1.0f, skipA, skipB, 1, 0);
            hit = scene->VisitAllStaticObjects(checker);
        } else {
            MechanicCollisionChecker checker(fiber, -1.0f, skipA, 0, 1, 0);
            hit = scene->VisitAllStaticObjects(checker);
        }
    }
    return hit;
}

float CAIFilterGlobal::GetCollisionDistLineToEnvironment(const CVector3 &start, const CVector3 &end, CAIFilterObject *filter, float distance) {
    CLine3 line;
    line.Set(start, end);
    CCollision collision;
    CScene *scene = &g_scene;
    ISceneNode *world = (ISceneNode *)scene->world;
    int result = 1;
    if (!world) {
        return -1.0f;
    }
    CVolFiber fiber(line);
    IVolume *volume = (IVolume *)world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    if (volume) {
        result = volume->TestCollision(fiber, collision, true);
    }
    int hit = result != 1;
    if (hit) {
        distance *= collision.depth;
    }
    ISceneNode *skip = 0;
    if (filter) {
        skip = (*(BSGO_Basic **)((char *)filter->scriptObject + 0x20))->GetSceneNode();
    }
    MechanicCollisionChecker checker(fiber, distance, skip, 0, 0, 0);
    scene->VisitAllStaticObjects(checker);
    if (!(checker.nearest >= distance)) {
        distance = checker.nearest;
        hit = 1;
    }
    if (hit) {
        return distance;
    }
    return -1.0f;
}
