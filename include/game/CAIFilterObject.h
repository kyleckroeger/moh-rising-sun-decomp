// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Links an AI object to its script object. The table pointer follows the data.
#ifndef GAME_CAIFILTER_OBJECT_H
#define GAME_CAIFILTER_OBJECT_H
class CAIObject;
class BSObject;
class CVector3;

class CAIFilterObject {
  public:
    virtual ~CAIFilterObject();
    void LinkGameObject(void *);
    CAIFilterObject(BSObject *);
    BSObject *GetScriptObject() const;
    void *GetBSGO() const;
    virtual void SetMoveTarget(const CVector3 &);
    void *gameObject;   // +0x00; the owning doodad, stored by LinkGameObject.
    CAIObject *object;  // +0x04
    BSObject *scriptObject; // +0x08
    void *bsgo;         // +0x0c; the script object's word at +0x20.
};

#endif
