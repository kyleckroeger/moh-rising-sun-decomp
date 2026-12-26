// CCompartment: one streamed piece of a level, with its models, animated textures, placed instances and collision
// databases. Class, method and static member names come from the symbols; member names are inferred.
// See docs/Rendering.md and docs/Loading.md.
#ifndef GAME_COMPARTMENT_H
#define GAME_COMPARTMENT_H
#pragma interface
#include "CDBObject.h"
#include "SceneNode.h"
// Read <vector> first for the real containers. A file that doesn't use the models has a view of them instead, because
// the container headers would change its string pool.
#ifdef _STLP_VECTOR
#include "AnimShape.h"
#include "EAGLLoader.h"
#include "EAGLModel.h"
#endif

namespace dwi {
template <class T> class fast_vec;
}
class AnimShape;
class CDrawContext;
class CExplosion;
class CLight;
class CPTHeader;
class CProjector;
class CRtcFile;
class CScreen;
class CompartmentSymbols;
class PartitionNode;
struct InstanceDef;
namespace EAGL {
class Model;
}

// A light that reaches the compartment, with its index among the scene's visible lights.
struct CompartmentLight {
    CLight *light;
    int index;
};

class CCompartment : public ISceneNode {
  public:
    // The models of one instance definition; one per variation, or a single shared one.
    class CInstanceModel
#ifdef _STLP_VECTOR
    {
      public:
        CInstanceModel() {}
        void LoadInstDef(InstanceDef *, int, CRtcFile *, CPTHeader *);
        EAGL::Model *GetVariation(int);
        void ReserveModelSpace(int);
        void DeleteLoaders();
        void SetModelMatrix(const MATRIX4 &);
        void GetBoundingSphere(COORD3 &, float &);
        _STL::vector<EAGL::Model *> models;
        _STL::vector<EALA::Resource::Pointer<EALA::EAGLLoader> > loaders; // +0x10
    }
#endif
    ;

    CCompartment();
    virtual ~CCompartment();
    static void InitClass(CScreen *);
    static void GlobalReset();
    static void LoadShared();
    static void UnLoadShared();
    static CCompartment *GetShared();
    void Init(int, char *, CPTHeader *, CDB *, CRtcFile *);
    void InitCDB(int, char *, CDB *);
    void DeInit();
    void BeginUpdate(float);
    int DoTextureSwap(int);
    void HandleExplosion(const CExplosion &);
    virtual void Draw(CDrawContext &);
    void DrawShadows(CDrawContext &);
    virtual unsigned int IsDrawEnabled() const;
    virtual int IsVisible(CDrawContext &) const;
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;

    void Init(CRtcFile *);
    void InitGeomExt(PartitionNode *);
    void InitGeomExt(PartitionNode *, int, EAGL::Model *, int &);
    void InitInstances(CRtcFile *);
    void DeleteInstanceLoaders();
    int GetInstanceType(int);
    EAGL::Model *GetInstanceModel(int, int);
    void HideNodes(PartitionNode *);
    void CullTreeNodes(PartitionNode *, unsigned int, unsigned int);
    void EnableOrDisablePrimers(int);
    void BuildSymbolLookup();
    template <class T> void GetVariableFromSymbolLookup(T &, const char *, const char *, int);
    static void DrawCompartment(CDrawContext &, void **);
    static void DrawInstance(CDrawContext &, void **);

#ifdef GAME_WHOLE_FILE
    CVector3 RemovedFunction() const; // Stand-in; see compartment.cpp.
#endif

    static CProjector *ms_pProjector; // Nothing reads it; the name survives in the file's startup symbol.
    static dwi::fast_vec<CompartmentLight> *ms_pLights; // Those of the compartment being drawn.
    static void *ms_pUnknown; // A zero after ms_pLights that nothing reads and the symbol table lacks.

    CompartmentSymbols *symbols; // +0x38, while Init binds the variables.
    unsigned int unknown3c;
    CCDBObject collisionVolume;
    CCDBObject detailVolume;
    int index;
    char *name;
    CPTHeader *primerTable;
    CDB *database;
    CDB *detailDatabase;
    unsigned int drawEnabled;
    int releasePending; // +0xb8; set when absent from the new acquire set.
#ifdef _STLP_VECTOR
    typedef _STL::vector<EALA::Resource::Pointer<EALA::EAGLLoader> > LoaderList;
    _STL::vector<EAGL::Model *> models; // +0xbc
    LoaderList loaders;
    _STL::vector<EAGL::Model *> extraModels; // +0xdc
    LoaderList extraLoaders;
    _STL::vector<CInstanceModel> instanceModels; // +0xfc
    _STL::vector<AnimShape> animShapes;          // +0x10c; updated each frame.
    _STL::vector<AnimShape> swapShapes;          // +0x11c; stepped by DoTextureSwap.
#else
    unsigned int containers[7][4];
#endif
    unsigned int unknown12c; // Start-up code gives world_object.cpp's array a stride of 304.
};
typedef char CheckCompartmentSize[sizeof(CCompartment) == 304 ? 1 : -1];

#endif
