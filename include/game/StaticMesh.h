#ifndef GAME_STATICMESH_H
#define GAME_STATICMESH_H
#pragma interface
#include "CMatrix.h"
#include "CVector3.h"
#include "DrawContext.h"
#include "EAGLLoader.h"

// Class, method and static member names come from the symbol table. Member names are inferred from
// the reconstructed methods.
class AnimShape;
class CAnimObject;
class MaterialAnim;
namespace EAGL { class Model; }
namespace _STL {
template <class T> class allocator;
template <class T, class Allocator> class vector;
}

// A mesh part's bounding data within the loaded file.
struct StaticMeshPart {
    unsigned char unknown00[108];
    CVector3 boxMin;     // +0x6c, three floats used
    CVector3 boxMax;     // +0x7c, three floats used
    float center[3];     // +0x8c
    float radius;        // +0x98
};

struct MaterialAnimList {
    int count;
    MaterialAnim *anims[1];
};

// A mesh file's image, read in place.
struct StaticMesh {
    unsigned int unknown00, size;
    struct ShapeNames {
        int count;
        char names[1]; // Zero-terminated, one after the other.
    } *shapes;
    int shapeBytes;
    struct Block {
        void *data;
        unsigned int size;
    } blocks[2]; // The files of the two models.
    union {
        struct {
            StaticMeshPart *part0; // +0x20
            StaticMeshPart *part1; // +0x24
        };
        StaticMeshPart *parts[2]; // Indexed by CPlayerWeaponObject::DrawWeapon.
        EAGL::Model *models[2];   // StaticMeshPart is a view of a model's bounds.
    };
    EALA::Resource::Pointer<EALA::EAGLLoader> loaders[2]; // +0x28
    int nodeCount;                                        // +0x30
    int relocation[2], unknown3c;
    MaterialAnimList *materialAnims; // +0x40
    unsigned int unknown44[3];
    struct Node {
        CMatrix matrix;
        unsigned int id, unknown44, unknown48, unknown4c;
    } nodes[1]; // +0x50; nodeCount of them.
};
typedef char CheckStaticMeshSize[sizeof(StaticMesh) == 160 ? 1 : -1];

class CStaticMesh {
public:
    CStaticMesh();
    CStaticMesh(StaticMesh *mesh, bool load);
    void Init();
    void Init(void *mesh, bool load);
    void InitAnimatedTexturesOnly();
    static void RegisterAllTextures();
    static void UnRegisterAllTextures();
    static void InitClass(class CScreen *);
    void SetAllShapesClamped();
    static bool m_shapesRegistered;
    static void *m_pSingleFrameTextures;
    void RebindAnimatedTextures();
    void GetCenter(CVector3 &center) const;
    static void DrawMesh(CDrawContext &context, void **parameters);
    void GetBasis(CVector3 &right, CVector3 &up, CVector3 &front) const;
    virtual ~CStaticMesh();
    virtual void Update(float elapsed);
    virtual void SetFrame(int) {}
    virtual void Draw(CDrawContext &context, int, unsigned int, ERenderBins, ERenderBins);
    virtual void EnableLighting(bool enable) { lighting = enable; }
    virtual void EnableFogging(bool enable) { fogging = enable; }
    virtual bool IsLightingEnabled() { return lighting; }
    virtual bool IsFoggingEnabled() { return fogging; }
    virtual unsigned int IsDrawEnabled() const;
    virtual int IsVisible(CDrawContext &context) const;

    StaticMesh *mesh;   // +0x00
    bool lighting;      // +0x04
    bool fogging;       // +0x08
    _STL::vector<AnimShape, _STL::allocator<AnimShape> > *animShapes; // +0x0c
    int drawModes[2];   // +0x10, the cached mode of each part; the name is inferred
};

class CStaticAnimMesh : public CStaticMesh {
public:
    CStaticAnimMesh();
    void Init(int frameCount, int ticks);
    void Init(int frame, void *mesh, bool load);
    int GetNumFrames() const;
    int GetTicksPerFrame() const;
    virtual ~CStaticAnimMesh();
    virtual void SetFrame(int frame) { mesh = frames[frame]; }
    virtual void Draw(CDrawContext &context, int, unsigned int, ERenderBins, ERenderBins);

    StaticMesh **frames; // +0x1c
    int numFrames;       // +0x20
    int ticksPerFrame;   // +0x24
};

inline CStaticAnimMesh::CStaticAnimMesh() : frames(0), numFrames(0) {}

// The original has both direct inlining and a standalone definition. Keep
// this after CStaticAnimMesh, whose constructor calls the standalone body.
inline CStaticMesh::CStaticMesh()
    : mesh(0), lighting(1), fogging(1), animShapes(0) {
    drawModes[0] = -1;
    drawModes[1] = -1;
}
#endif
