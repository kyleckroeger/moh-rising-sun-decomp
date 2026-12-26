#ifndef GAME_MECHANIC_COLLISION_CHECKER_H
#define GAME_MECHANIC_COLLISION_CHECKER_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original AIFilter.cpp; member names are descriptive.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "AIFilterGlobal.h"
#include "Volume.h"
#include "CLine3.h"
#include "Fiber.h"
#include "AITargeting.h"
#include "BSGameObject.h"

// The implicit destructor restores the visitor base table after destroying the fiber.
class MechanicCollisionChecker : public dwi::IVisitor<ISceneNode> {
  public:
    MechanicCollisionChecker(const CVolFiber &f, float d, ISceneNode *a, ISceneNode *b, bool stop, int skipScript)
        : fiber(f), stopAtFirstHit(stop), ignoreScript(skipScript), distance(d), nearest(d), skipA(a), skipB(b) {}
    virtual bool Visit(ISceneNode &);
    unsigned char unknown04[12];
    CVolFiber fiber;       // +0x10
    bool stopAtFirstHit;   // +0x60, four-byte ProDG bool returned directly by Visit.
    int ignoreScript;      // +0x64
    float distance;        // +0x68
    float nearest;         // +0x6c
    ISceneNode *skipA;     // +0x70
    ISceneNode *skipB;     // +0x74
    // Inferred: all three line checks reserve 128 bytes for a checker; nothing here reads the rest.
    unsigned char unknown78[8];
};
#endif
