// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include "SkyBox.h"
#include "Toilet.h"

static inline CMatrix *InitMatrix(CMatrix *matrix) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return matrix;
}

inline void CStaticMesh::EnableLighting(bool value) { lighting = value; }
inline void CStaticMesh::EnableFogging(bool value) { fogging = value; }

void DebugMsg(const char *, ...);

CSkyBox::CSkyBox(CScreen &target) : screen(&target) {
    CMatrix *matrix = InitMatrix(&transform);
    matrix->GetSlot(0);

    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    const char *name = (const char *)resource->data[1]->value;
    if (!name) {
        DebugMsg("WARNING: no skybox mesh specified in level .crp file. Skybox drawing is disabled.\n");
        enabled = 0;
        screen->SetClear(true);
    } else {
        enabled = 1;
        screen->SetClear(false);
        matrix->SetPos(CVector3(resource->data[2]->scalar, resource->data[3]->scalar,
                                resource->data[4]->scalar));
        mesh.Init(TLT_LoadFileFromLevelBigFile(name, 0), true);
        mesh.CStaticMesh::EnableFogging(false);
        mesh.CStaticMesh::EnableLighting(false);
        mesh.SetAllShapesClamped();
    }
}
