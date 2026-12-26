// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference (parts are adapted
// from its CC0 src/game/AIFilter.cpp): the layer between the AI and the game. The AI's collision queries and spline
// paths, and the filter objects that fill each AI object from its script's trigger fields. Member names and field
// meanings are descriptive. See docs/Behaviors.md, docs/Paths.md, docs/research/frontline-mid.md and
// docs/research/frontline-gameplay.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "AIFilterGlobal.h"
#include "BPD.h"
#include "AISplinePath.h"
#include "Endian.h"
#include "MechanicCollisionChecker.h"
#include "AIFilterStorage.h"
#include "SceneObjects.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "Weapon.h"
#include "AIDoodad.h"
#include "AIPathSearch.h"

extern unsigned int GetFrameCount();

// The file's startup function is named after this variable, so it was the first global defined here, with an initializer.
// The original symbol table doesn't list the variable itself, and nothing uses it. Its place is inferred: the one gap in
// the data between the files before and after this one.
float CAIFilterGlobal::s_rNextSoundPropagateTime = 0.0f;
CAIFilterGlobal g_aigAIFilterGlobalObject;

CAIFilterGlobal::CAIFilterGlobal() {
    frameCount = 0;
    time = 0.0f;
    splineManager = 0;
    field10 = 0x2400;
}

void CAIFilterGlobal::UpdateFromGlobals(float delta) {
    frameCount = GetFrameCount();
    time += delta * (1.0f / 60.0f);
}

void CAIFilterGlobal::UpdateToGlobals() {}

void CAIFilterGlobal::CreateSplinePathManager(void *base, BPDPolyPath *paths, int count) {
    if (count) {
        splineManager = new ("source/ai_core/Filter/AIFilter.cpp:391") CAISplinePathManager(count);
        splineManager->AllocateGenerateBuffers();
        for (int i = 0; i < count; ++i, ++paths) {
            ChangeEndian(paths->id);
            ChangeEndian(paths->pointCount);
            ChangeEndian(paths->points);
            paths->points = (PropVec3 *)((int)base + (int)paths->points);
            for (int j = 0; j < paths->pointCount; ++j) {
                PropVec3 *point = &paths->points[j];
                ChangeEndian(point->x);
                ChangeEndian(point->y);
                ChangeEndian(point->z);
            }
            splineManager->GenerateSplinePath(i, paths->id, paths->pointCount, paths->points);
        }
        splineManager->FreeGenerateBuffers();
    }
}

void CAIFilterGlobal::ResetSplinePathManager(void *, BPDPolyPath *, int) {
    CAreaSearchNode::Reset();
    CAIObject::ResetGlobalList();
}

void CAIFilterGlobal::ShutdownSplinePathManager() {
    delete splineManager;
    splineManager = 0;
}

CAISplinePath *CAIFilterGlobal::GetSplinePath(unsigned int id, bool reverse) const {
    if (reverse)
        id += 0x1000000;
    CAISplinePathManager *manager = splineManager;
    unsigned int i;
    for (i = 0; i < manager->pathCount && manager->paths[i].id != id; ++i) {}
    // Preserve the original one-past-end result when the ID is absent.
    return &manager->paths[i];
}

void CAIFilterGlobal::EnableAllAStarPathNodes() {}

void CAIFilterGlobal::DisableCollidingAStarPathNodes(const IVolume *) {}

bool MechanicCollisionChecker::Visit(ISceneNode &node) {
    bool result = &node == skipA;
    if (result)
        return false;
    result = &node == skipB;
    if (result)
        return false;
    result = false;
    CCollision collision;
    EClsnId id = node.GetCollisionId();
    bool valid = false;
    if (id != -1 && id != 16 && id != 22 && id != 14)
        valid = true;
    if (ignoreScript)
        valid &= id != 15 && id != 17;
    if (valid) {
        IVolume *volume = (IVolume *)node.GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        if (volume && volume->TestCollision(fiber, collision, false) != 1) {
            if (!(distance <= 0.0f)) {
                float hit = distance * collision.depth;
                if (!(hit >= nearest))
                    nearest = hit;
            }
            return stopAtFirstHit;
        }
    }
    return result;
}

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

CAIFilterObject::CAIFilterObject(BSObject *script) { scriptObject = script; }

CAIFilterObject::~CAIFilterObject() {}

void CAIFilterObject::LinkGameObject(void *game) { gameObject = game; }

CAIFilterSoldierObject::CAIFilterSoldierObject(BSObject *script) : CAIFilterObject(script) {
    void *place = FilterObjectStorage(this, EmbeddedAIObject);
    object = new (place) CAISoldierObject(this);
}

CAIFilterSoldierObject::~CAIFilterSoldierObject() {
    if (object)
        delete object;
}

void *CAIFilterSoldierObject::operator new(unsigned int, void *place) { return place; }

void CAIFilterSoldierObject::operator delete(void *) {}

void CAIFilterSoldierObject::SetOneTimeVars() {
    CAISoldierDoodad *doodad = (CAISoldierDoodad *)gameObject;
    CAISoldierObject *ai = (CAISoldierObject *)object;
    doodad->GetSceneNode();
    bsgo = *(void **)((char *)scriptObject + 0x20);
    BSObject *script = (BSObject *)((ISceneNode *)doodad->soldier)->GetScriptObject();

    unsigned char delay = script->nativeObject->GetInt("ReactionDelay");
    if (delay == 0)
        ai->parameters.reactionDelay = 0.1f;
    else
        ai->parameters.reactionDelay = (unsigned int)delay * 0.1f;
    switch ((unsigned char)script->nativeObject->GetInt("TrackingDelay")) {
    case 0:
        ai->parameters.trackingDelay = 0.2f;
        break;
    case 1:
        ai->parameters.trackingDelay = 0.66f;
        break;
    case 2:
        ai->parameters.trackingDelay = 0.99f;
        break;
    }

    ai->SetAccuracy(script->nativeObject->GetInt("Accuracy"));
    ai->team = script->nativeObject->GetInt("Team");
    ai->unknown599 = 4;
    ai->id = script->nativeObject->GetInt("ID");
    ai->health = ai->maxHealth = script->nativeObject->GetInt("HitPoints");
    ai->UpdateFromGameObject((IMovingSceneNode *)doodad->GetSceneNode());
}

static inline CWeapon *GetWeapon(const CSoldierObject *soldier) {
    return soldier->weapons[soldier->currentWeaponSlot];
}

static inline float GetBulletSpeed(CWeapon *weapon) {
    float speed = 1.0f;
    if (weapon)
        speed = weapon->GetBulletSpeed();
    return speed;
}

static inline int GetWeaponClass(const CWeapon *weapon) {
    if (!weapon)
        return -1;
    return weapon->GetClass();
}

void CAIFilterSoldierObject::UpdateManualUpdateVars() {
    CAISoldierDoodad *doodad = (CAISoldierDoodad *)gameObject;
    CAITargeting &targeting = object->targeting;
    targeting.inverseBulletSpeed = 1.0f / GetBulletSpeed(GetWeapon(doodad->soldier));
    targeting.weapon = GetWeaponClass(doodad->soldier->GetCurrentWeapon());
}

CAIFilterTankObject::CAIFilterTankObject(BSObject *script) : CAIFilterObject(script) {
    void *place = FilterObjectStorage(this, EmbeddedAIObject);
    object = new (place) CAITankObject(this);
}

CAIFilterTankObject::~CAIFilterTankObject() {
    if (object)
        delete object;
}

void *CAIFilterTankObject::operator new(unsigned int, void *place) { return place; }

void CAIFilterTankObject::operator delete(void *) {}

void CAIFilterTankObject::SetOneTimeVars() {
    CAITankDoodad *doodad = (CAITankDoodad *)gameObject;
    CAITankObject *ai = (CAITankObject *)object;
    scriptObject = (BSObject *)doodad->GetSceneNode()->GetScriptObject();
    bsgo = *(void **)((char *)scriptObject + 0x20);
    BSObject *script = (BSObject *)((ISceneNode *)doodad->tank)->GetScriptObject();

    unsigned char delay = script->nativeObject->GetInt("ReactionDelay");
    if (delay == 0)
        ai->parameters.reactionDelay = 0.1f;
    else
        ai->parameters.reactionDelay = (unsigned int)delay * 0.1f;
    switch ((unsigned char)script->nativeObject->GetInt("TrackingDelay")) {
    case 0:
        ai->parameters.trackingDelay = 0.2f;
        break;
    case 1:
        ai->parameters.trackingDelay = 0.66f;
        break;
    case 2:
        ai->parameters.trackingDelay = 0.99f;
        break;
    }

    ai->SetAccuracy(script->nativeObject->GetInt("Accuracy"));
    ai->team = script->nativeObject->GetInt("Team");
    ai->unknown599 = 7;
    ai->id = script->nativeObject->GetInt("ID");
    ai->health = ai->maxHealth = script->nativeObject->GetInt("HitPoints");
    ai->GetTargeting().weapon = 21;
    ai->UpdateFromGameObject((IMovingSceneNode *)doodad->GetSceneNode());
}

void CAIFilterTankObject::UpdateManualUpdateVars() {}

CAIFilterPlayerObject::CAIFilterPlayerObject(BSObject *script) : CAIFilterObject(script) {
    // As in the other two filters, but the player has no room after the filter: this gives no place and goes unused.
    void *place = FilterObjectStorage(this, SeparateAIObject);
    object = new ("source/ai_core/Filter/AIFilter.cpp:1265") CAIPlayerObject(this);
}

CAIFilterPlayerObject::~CAIFilterPlayerObject() {
    if (object)
        delete object;
}

void CAIFilterPlayerObject::SetOneTimeVars() {
    CAIPlayerDoodad *doodad = (CAIPlayerDoodad *)gameObject;
    CAIPlayerObject *ai = (CAIPlayerObject *)object;
    scriptObject = (BSObject *)doodad->GetSceneNode()->GetScriptObject();
    bsgo = *(void **)((char *)scriptObject + 0x20);
    BSObject *script = (BSObject *)((ISceneNode *)doodad->player)->GetScriptObject();
    ai->team = script->nativeObject->GetInt("Team");
    ai->unknown599 = 5;
    ai->id = script->nativeObject->GetInt("ID");
    ai->health = ai->maxHealth = script->nativeObject->GetInt("HitPoints");
    ai->UpdateFromGameObject((IMovingSceneNode *)doodad->GetSceneNode());
}

void CAIFilterPlayerObject::UpdateManualUpdateVars() {}

// Inline in the original: the compiler put them after the file's startup code. Other files call them, so the definitions
// were here and not in the class.
inline BSObject *CAIFilterObject::GetScriptObject() const { return scriptObject; }
inline void *CAIFilterObject::GetBSGO() const { return bsgo; }
inline void CAIFilterObject::SetMoveTarget(const CVector3 &) {}

inline void CAIFilterSoldierObject::SetMoveTarget(const CVector3 &target) {
    ((CAnimObject *)GetAIDoodad()->soldier)->SetMoveTarget(target);
}

inline CAISoldierDoodad *CAIFilterSoldierObject::GetAIDoodad() const { return (CAISoldierDoodad *)gameObject; }
inline CAISoldierObject *CAIFilterSoldierObject::GetAIObject() const { return (CAISoldierObject *)object; }
inline CAITankObject *CAIFilterTankObject::GetAIObject() const { return (CAITankObject *)object; }
inline CAIPlayerObject *CAIFilterPlayerObject::GetAIObject() const { return (CAIPlayerObject *)object; }
