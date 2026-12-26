// AI-assisted reconstruction from GR8E69 skybox.cpp. See docs/Rendering.md.
#pragma implementation "SkyBox.h"
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDraw.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "SkyBox.h"
#include "Toilet.h"

void DebugMsg(const char *, ...);

inline void CStaticMesh::EnableLighting(bool value) { lighting = value; }
inline void CStaticMesh::EnableFogging(bool value) { fogging = value; }

CSkyBox *CSkyBox::mspSingleton = 0;
int CSkyBox::mspInitialized = 0;
int CSkyBox::msbAllocated = 0;
static unsigned char SkyBoxSingletonBuf[sizeof(CSkyBox)] __attribute__((aligned(16)));

// CSkyBox: the singleton's storage and lifetime, its update and its draw (the mesh drawn around
// the camera's position, followed by a command that clears the depth buffer).
void *CSkyBox::operator new(unsigned int size) {
    msbAllocated = 1;
    return SkyBoxSingletonBuf;
}

void CSkyBox::operator delete(void *p) {
    msbAllocated = 0;
}

void CSkyBox::InitClass() {
    mspInitialized = 1;
}

void CSkyBox::ShutdownClass() {
    if (mspSingleton)
        DestroyInstance();
    mspInitialized = 0;
}

CSkyBox *CSkyBox::CreateInstance(CScreen &screen) {
    return mspSingleton = new CSkyBox(screen);
}

CSkyBox *CSkyBox::GetInstance() {
    return mspSingleton;
}

void CSkyBox::DestroyInstance() {
    if (mspSingleton)
        delete mspSingleton;
    mspSingleton = 0;
}

static void ClearZBufferCommand(CDrawContext &context, void **) {
    context.ClearZBuffer();
}

void CSkyBox::BeginUpdate(float elapsed) {
    mesh.Update(elapsed);
}

static inline void InvertInPlace(CMatrix &m) {
    CMatrix::s_TempMat = m;
    m.FastInverse(CMatrix::s_TempMat);
}

void CSkyBox::Draw(CDrawContext &context) {
    if (enabled) {
        CMatrix *saved = context.modelView;
        CMatrix transform = this->transform;
        CMatrix inverse = *context.worldToCamera;
        InvertInPlace(inverse);
        CVector3 position = inverse.GetPos();
        transform.Translate(position);
        context.modelView = &transform;
        mesh.Draw(context, 0, 1, (ERenderBins)0, (ERenderBins)1);
        DrawCommand command;
        command.sortKey = 0;
        command.execute = ClearZBufferCommand;
        context.AddCommand((ERenderBins)2, command);
        context.modelView = saved;
    }
}

CSkyBox::CSkyBox(CScreen &target) : screen(&target), transform(1) {
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    const char *name = (const char *)resource->data[1]->value;
    if (!name) {
        DebugMsg("WARNING: no skybox mesh specified in level .crp file. Skybox drawing is disabled.\n");
        enabled = 0;
        screen->SetClear(true);
    } else {
        enabled = 1;
        screen->SetClear(false);
        transform.SetPos(CVector3(resource->data[2]->scalar, resource->data[3]->scalar,
                                resource->data[4]->scalar));
        mesh.Init(TLT_LoadFileFromLevelBigFile(name, 0), true);
        mesh.CStaticMesh::EnableFogging(false);
        mesh.CStaticMesh::EnableLighting(false);
        mesh.SetAllShapesClamped();
    }
}

// CSkyBox's destructor, which holds the class table, and its visibility queries.
CSkyBox::~CSkyBox() {
    screen->SetClear(true);
}

int CSkyBox::IsVisible(CDrawContext &) const {
    return 1;
}

unsigned int CSkyBox::IsDrawEnabled() const {
    return enabled;
}
