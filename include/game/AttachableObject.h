// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CAttachableObject: a static object that carries up to
// 20 others on its mesh's attach nodes. Slot order from the original table at 0x802e50a8; member names are descriptive.
#ifndef GAME_ATTACHABLE_OBJECT_H
#define GAME_ATTACHABLE_OBJECT_H
#pragma interface // AttachableTankDestructors.cpp emits the table and the weak destructor.
#include "StaticObject.h"
class CAnimObject;
class CPlayerObject;
class CAttachableObject : public CStaticObject {
  public:
    CAttachableObject();
    // The original's copy is weak, and derived destructors inline it.
    virtual ~CAttachableObject() {}
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void CommitAI();
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    virtual int IsVisible(CDrawContext &) const;
    virtual int GetObjectType() const;
    virtual int FindAttachNode(int, CMatrix *); // Slot 105.

    int GetFreeAttachSlot();
    int GetFirstChildHandle();
    int GetNextChildHandle(int);
    ISceneNode *GetChild(int);
    int AttachObject(CStaticObject *, int);
    int AttachObject(CPlayerObject *, int, bool);
    int AttachObject(CAnimObject *, int);
    int AttachAndAlignObject(CAnimObject *, int);
    int DetachObject(ISceneNode *);
    void DetachAllObjects();
    void UpdateAttachedObjects();
    void UpdateSingleAttachedObject(int);

    // The part of the mesh record behind `model` that holds the attach nodes: their count and the first
    // 80-byte node, with its id at +0x40.
    struct AttachMesh {
        struct Node {
            CMatrix matrix;
            int id;
            unsigned char unknown_44[12];
        };
        unsigned char unknown_0[0x30];
        int nodeCount;
        unsigned char unknown_34[0x50 - 0x34];
        Node nodes[1];
    };
    AttachMesh **Mesh() const { return (AttachMesh **)model; } // Descriptive.
    unsigned char unknown_2f0[0x300 - 0x2f0];
    ISceneNode *children[20];          // +0x300
    CheckedMatrix childMatrices[20];  // +0x350
    int childTypes[20];                // +0x850; 1 static, 2 animated, 3 player.
    unsigned int childQueueIdentity[20]; // +0x8a0
    int childNodes[20];                // +0x8f0
    CheckedMatrix mountBase;          // +0x940; inverted for mounted player rotation.
};
typedef char AttachableObjectSizeCheck[sizeof(CAttachableObject) == 0x980 ? 1 : -1];
#endif
