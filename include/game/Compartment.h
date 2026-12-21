// AI-assisted scoped reconstruction from GR8E69; see docs/Collision.md. Only the members
// these fragments read are named; the offsets come from the code and the names are
// descriptive.
#ifndef GAME_COMPARTMENT_H
#define GAME_COMPARTMENT_H
#include "CDBObject.h"
#include "SceneNode.h"

class CompartmentSymbols;
class PartitionNode;
class CDrawContext;
class CScreen;
class CPTHeader;
class CRtcFile;

class CExplosion;
class AnimShape;
namespace EAGL {
class Model;
}
class CCompartment : public ISceneNode {
  public:
    class CInstanceModel;
    CCompartment();
    virtual ~CCompartment();
    void Init(int, char *, CPTHeader *, CDB *, CRtcFile *);
    void Init(CRtcFile *);
    void InitInstances(CRtcFile *);
    void HideNodes(PartitionNode *);
    void CullTreeNodes(PartitionNode *, unsigned int, unsigned int);
    static void DrawCompartment(CDrawContext &, void **);
    static void DrawInstance(CDrawContext &, void **);
    static struct CompartmentLights *ms_pLights;
    void InitGeomExt(PartitionNode *);
    void InitGeomExt(PartitionNode *, int, EAGL::Model *, int &);
    void BuildSymbolLookup();
    template <class T> void GetVariableFromSymbolLookup(T &, const char *, const char *, int);
    void InitCDB(int, char *, CDB *);
    static void GlobalReset();
    void DrawShadows(CDrawContext &);
    virtual int IsVisible(CDrawContext &) const;
    void HandleExplosion(const CExplosion &);
    static CCompartment *GetShared();
    static void InitClass(CScreen *);
    static void LoadShared();
    static void UnLoadShared();
    void DeInit();
    int DoTextureSwap(int);
    void BeginUpdate(float);
    void DeleteInstanceLoaders();
    int GetInstanceType(int);
    EAGL::Model *GetInstanceModel(int, int);
    void EnableOrDisablePrimers(int);
    virtual unsigned int IsDrawEnabled() const;
    virtual int GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual int GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    unsigned char unknown_after_node[56 - sizeof(ISceneNode)];
    CompartmentSymbols *symbols; // +0x38
    unsigned char unknown3c[4];
    CCDBObject collisionVolume;
    CCDBObject detailVolume;
    int index;
    char *name;
    CPTHeader *primerTable;
    CDB *database;
    CDB *detailDatabase;
    unsigned int drawEnabled;
    int releasePending; // +0xb8; set when absent from the new acquire set.
    // The symbol table shows these are _STL::vector; this view keeps that header, whose inlines
    // own .rodata strings, out of the fragments that do not reach the members.
    template <class T> struct VectorView {
        T *start, *finish;
        unsigned char unknown08[8];
        T *begin() const { return start; }
        T *end() const { return finish; }
    };
    VectorView<EAGL::Model *> models; // +0xbc
    unsigned char unknowncc[0xfc - 0xcc];
    VectorView<CInstanceModel> instanceModels; // +0xfc
    VectorView<AnimShape> animShapes;          // +0x10c; updated each frame.
    VectorView<AnimShape> swapShapes;          // +0x11c; stepped by DoTextureSwap.
};

#endif
