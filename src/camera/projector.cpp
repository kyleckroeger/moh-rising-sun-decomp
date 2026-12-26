// AI-assisted reconstruction from GR8E69 projector.cpp.
#include "profile.h"
#include <map>
#include "ISceneNode.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "Projector.h"
#include "CharacterSkeleton.h"
#include "DrawContext.h"
#include "EAGLMemory.h"
#include "EffectAttachment.h"
#include "MatrixInit.h"
#include "MatrixProduct.h"
#include "ProjectorSystemDef.h"
#include "TARExtension.h"
#include "Toilet.h"

void *TLT_LoadFromRepository(const char *, int *, bool *);

typedef _STL::map<unsigned int, CProjectorSystemDef> ProjectorDefMap;

void *CProjector::g_MOH3ProjectionTexture = 0;
CScene *CProjector::m_pScene;
static int g_bReady = 0;
static CMatrix g_MOH3TextureProjector;
ProjectorList g_ProjectorList;
static ProjectorDefMap g_ProjectorSystemsDefs;

CProjectorSystemDef::CProjectorSystemDef() : resource(0), file(0), texture(0) {
}

CProjectorSystemDef::~CProjectorSystemDef() {
    delete texture;
    texture = 0;
    file = 0;
}

CProjectorSystemDef::CProjectorSystemDef(const CProjectorSystemDef &other)
    : resource(other.resource), file(other.file), texture(other.texture) {
}

CProjectorSystemDef::CProjectorSystemDef(LevelFileContentsStruct_ *contents) {
    resource = contents;
    int size;
    bool flag;
    char *data = (char *)TLT_LoadFromRepository((const char *)resource->data[1]->values[0], &size, &flag);
    SHAPE *shape = (SHAPE *)(data + *(int *)(data + 20));
    EAGL::TAR *tar = new ("source/display/projector.cpp:152") EAGL::TAR(shape);
    tar->SetClampMode(EAGL::CM_CLAMP);
    file = data;
    texture = tar;
}

CProjector::CProjector(CProjectorSystemDef &def)
    : previousProjector(0), nextProjector(0) {
    definition = &def;
    radius = 10.0f;
    shadowAlpha = 1.0f;
    enabled250 = 1;
    localToWorld.Ident();
    frustumParams[0] = def.resource->data[3]->scalar;
    frustumParams[1] = def.resource->data[4]->scalar;
    frustumParams[2] = def.resource->data[5]->scalar;
    frustumParams[3] = def.resource->data[6]->scalar;
    type = def.resource->data[2]->value;
    UpdateProjection();
}

void CProjector::UpdateProjection() {
    float a = frustumParams[0];
    float b = frustumParams[1];
    float d = frustumParams[3];
    float c = frustumParams[2];
    projection.Perspective(a, b, c, d);
    frustum.Set(a, b, c, d);
    SetTMLocalToWorld(localToWorld);
}

CProjector::~CProjector() {}

void *CProjector::operator new(unsigned int, void *p) { return p; }

void CProjector::operator delete(void *) {}

CProjector *CProjector::Alloc() {
    CProjectorPoolNode *projector = g_ProjectorList.free;
    if (projector) {
        g_ProjectorList.free = projector->next;
        projector->next = g_ProjectorList.active;
        g_ProjectorList.active = projector;
        g_ProjectorList.count++;
        return (CProjector *)projector;
    }
    return 0;
}

void CProjector::Release(CProjector *released) {
    CProjectorPoolNode *projector = (CProjectorPoolNode *)released;
    ProjectorList &list = g_ProjectorList;
    if (projector == list.active) {
        list.active = projector->next;
    } else {
        for (CProjectorPoolNode *walk = list.active; walk; walk = walk->next) {
            if (walk->next == projector) {
                walk->next = projector->next;
                break;
            }
        }
    }
    list.count--;
    projector->next = list.free;
    list.free = projector;
}

CProjector *CProjector::Create(unsigned int id, bool addToScene) {
    CProjector *projector = 0;
    ProjectorDefMap::iterator found = g_ProjectorSystemsDefs.find(id);
    if (found != g_ProjectorSystemsDefs.end()) {
        projector = Alloc();
        if (projector) {
            new (projector) CProjector(g_ProjectorSystemsDefs[id]);
            if (addToScene)
                g_scene.Add(*projector, 0);
        }
    }
    return projector;
}

int CProjector::Destroy(CProjector *projector) {
    g_scene.Remove(*projector);
    delete projector;
    Release(projector);
    return 0;
}

void CProjector::HandleEvent(ISubject *subject, ESubjectEvent event) {
    switch ((int)event) {
    case 1:
    case 2: {
        CMatrix m;
        CMatrix *p = &m;
        ((ISceneNode *)subject)->GetTMLocalToWorld(*p);
        SetTMLocalToWorld(*p);
        break;
    }
    case 4:
    case 8:
        Detach();
        MarkForDestruction(3);
        break;
    }
}

void CProjector::InitClass(CScene *scene) {
    m_pScene = scene;
    ProjectorList &list = g_ProjectorList;
    list.capacity = 16;
    list.storage = (CProjectorPoolNode *)DWI_alloc("source/system/freepool.h:38", 9984, 1024);
    list.active = 0;
    list.free = list.storage;
    list.count = 0;
    if (list.capacity > 0) {
        list.storage[list.capacity - 1].next = 0;
        for (int i = 0; i < list.capacity - 1; i++)
            list.free[i].next = &list.free[i + 1];
    }
    g_MOH3TextureProjector.Ident();
    g_MOH3ProjectionTexture = 0;
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)16, 0);
    while (resource) {
        CProjectorSystemDef def(resource);
        unsigned int key = def.resource->data[0]->values[0];
        g_ProjectorSystemsDefs[key] = def;
        resource = TLT_FindNextResourceByType((TLTResourceID)16, resource);
    }
    g_bReady = 1;
}

void CProjector::ShutdownClass() {
    g_bReady = 0;
    g_ProjectorSystemsDefs.clear();
    ProjectorList &list = g_ProjectorList;
    DWI_free(list.storage);
    g_ProjectorList.storage = 0;
    list.capacity = 0;
    list.count = 0;
    list.active = 0;
    list.free = 0;
}

void CProjector::StateSetup() {
    CMatrix view(1);
    CVector3 right = localToWorld.GetRight();
    CVector3 front = localToWorld.GetFront();
    CVector3 up = localToWorld.GetUp();
    CVector3 pos = localToWorld.GetPos();
    // Texture projection uses right, up, front axis order.
    CVector3 v(right.x, up.x, front.x);
    view.SetRight(v);
    v.Set(right.y, up.y, front.y);
    v.w = 1.0f;
    view.SetFront(v);
    v.Set(right.z, up.z, front.z);
    v.w = 1.0f;
    view.SetUp(v);
    v.Set(-(right.x * pos.x + right.y * pos.y + right.z * pos.z),
          -(up.x * pos.x + up.y * pos.y + up.z * pos.z),
          -(front.x * pos.x + front.y * pos.y + front.z * pos.z));
    v.w = 1.0f;
    view.SetPos(v);

    MultiplyRows(g_MOH3TextureProjector.row, view, projection);
    CMatrix bias;
    bias.BuildTrans(CVector3(0.5f, 0.5f, 0.0f));
    CMatrix::s_TempMat = g_MOH3TextureProjector;
    g_MOH3TextureProjector.Multiply(CMatrix::s_TempMat, bias);
}

int CProjector::GetType() { return type; }

void CProjector::Destroy() { Destroy(this); }

void CProjector::BeginUpdate(float) {
    if (subject) {
        CMatrix m;
        CMatrix *world = &m;
        ((ISceneNode *)subject)->GetTMLocalToWorld(*world);
        CMatrix *attach = attachMatrix;
        if (attach) {
            CMatrix::s_TempMat = *world;
            world->Multiply(*attach, CMatrix::s_TempMat);
        }
        const CMatrix *local = &offset;
        CMatrix::s_TempMat = *world;
        world->Multiply(*local, CMatrix::s_TempMat);
        SetTMLocalToWorld(*world);
    }
}

void CProjector::Draw(CDrawContext &) {
}

int CProjector::Attach(ISceneNode &parent, CMatrix *relative, unsigned int id) {
    EffectAttachment::Resolve(*this, parent, id);
    offset.Ident();
    if (relative)
        offset = *relative;
    CMatrix world;
    parent.GetTMLocalToWorld(world);
    SetTMLocalToWorld(world);
    Assign(&parent);
    g_scene.Remove(*this);
    g_scene.Add(*this, &parent);
    return 1;
}

int CProjector::Detach() {
    Assign(0);
    attachMatrix = 0;
    return 1;
}

unsigned int CProjector::IsDrawEnabled() const { return 0; }

void CProjector::GetTMLocalToWorld(CMatrix &m) const { m = localToWorld; }

void CProjector::GetPosition(CVector3 &v) const { v = localToWorld.GetPos(); }

void CProjector::GetRightward(CVector3 &v) const { v = localToWorld.GetRight(); }

void CProjector::GetForward(CVector3 &v) const { v = localToWorld.GetFront(); }

void CProjector::GetUpward(CVector3 &v) const { v = localToWorld.GetUp(); }

int CProjector::IsVisible(CDrawContext &context) const {
    const CVolFrustum *volume = &frustum;
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = volume->boundCenter;
    bound->SetRadius(volume->boundRadius);
    return context.IsSphereVisible(*(const COORD3 *)&(const CVector3 &)bound->GetCenter(), bound->radius);
}

void CProjector::SetTMLocalToWorld(const CMatrix &m) {
    localToWorld = m;
    frustum.Set(frustumParams[0], frustumParams[1], frustumParams[2], frustumParams[3]);
    frustum.Transform(localToWorld);
}
