// AI-assisted scoped reconstruction from GR8E69; see docs/Bullets.md. A melee blow, made on the stack by scripts and weapons.
#ifndef GAME_IMPACT_H
#define GAME_IMPACT_H
#ifndef GAME_WHOLE_FILE
#pragma interface // A fragment must not emit the class table; whole files follow the first out-of-line virtual.
#endif
#include "Bullet.h"
#include "Sphere.h"

class CImpact : public dwi::IVisitor<ISceneNode> {
  public:
    unsigned char unknown04[12];
    CVolSphere sphere;
    float damage, force, field38;
    EScriptBulletType type;
    ISceneNode *source;
    ISceneNode *closest;
    float distance;
    unsigned char unknown4c[4];
    CVector3 point;
    virtual ~CImpact();
    virtual bool Visit(ISceneNode &);
    int DamageClosestObject();

#ifdef GAME_WHOLE_FILE
    // Stand-ins: impact.cpp's .rodata holds a -1 before the constructor's constants and a 1 after them. The compiler emits a
    // class's inlines at the end of the file that owns its table, and the linker drops the unused ones, so these were
    // probably two more inlines of this class. Their names and bodies are guesses; a 1 is what returning a CVector3 needs.
    float UnknownBeforeConstructor() const { return -1.0f; }
#endif
    CImpact(CScene &scene, const CVector3 &where, float radius, float damage, float force,
            float value, EScriptBulletType type, ISceneNode *source)
        : sphere(radius, where), damage(damage), force(force), field38(value), type(type),
          source(source), closest(0), distance(9999.0f) {
        scene.VisitAllNodesInVolume(*this, sphere, (ISceneNode::EVolumeType)0, true);
        if (closest)
            DamageClosestObject();
    }
#ifdef GAME_WHOLE_FILE
    CVector3 UnknownAfterConstructor() const { return point; }
#endif
};

#endif
