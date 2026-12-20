// AI-assisted reconstruction from GR8E69. See docs/research/character-mesh.md.
#ifndef MOH_CHARACTER_MESH_H
#define MOH_CHARACTER_MESH_H
#pragma interface
#include "ResourceTypes.h"
#include "DrawContext.h"
#include "EAGLTransform.h"
#include "EAGLModel.h"
struct ShapeFile;
extern "C" void *DWI_alloc(const char *, int, int);

namespace EALA {
namespace Character {
class Mesh : public Resource {
  public:
    struct Geometry {
        Geometry() : group(0), firstPass(1), hidden(0) {}
        EAGL::Model::Group *group;
        int firstPass;
        int hidden;
    };
    struct StringCompare : public _STL::binary_function<const char *, const char *, bool> {
        bool operator()(const char *a, const char *b) const { return strcasecmp(a, b) < 0; }
    };
    typedef _STL::map<const char *, Geometry, StringCompare> GeometryMap;
    typedef _STL::map<SHAPE *, EAGL::Model::TARList> ShapeMap;

    static Pointer<Mesh> Alloc(const char *, bool);
    void *operator new(unsigned int n, const char *label) { return DWI_alloc(label, n, 1024); }
    Mesh(const char *, bool);
    virtual ~Mesh();
    void DrawSetup(bool firstPass);
    void Draw(CDrawContext &, bool);
    void Bind(ShapeFile *);
    void Show(const char *);
    void Hide(const char *);

    Pointer<EAGLLoader> loader;
    EAGL::Model *model;
    ShapeMap shapes;
    GeometryMap geometry;
    int noSortedPass;
};
} // namespace Character
} // namespace EALA
#endif
