// AI-assisted reconstruction of the particle definition base classes; see docs/ParticleRecipes.md.
#include "TARExtension.h"
#include "StaticMesh.h"
#include "ParticleDef.h"
void *TLT_LoadFromRepository(const char *, int *, bool *);
CParticleDef::CParticleDef() {}
CParticleDef::~CParticleDef() {}
void CParticleDef::Init(LevelFileContentsStruct_ *c) { contents = c; }
bool CParticleDef::IsValid() { return contents != 0; }
CProcParticleDef::CProcParticleDef() {}
CProcParticleDef::~CProcParticleDef() {
    if (texture) {
        delete texture;
        texture = 0;
    }
}
void CProcParticleDef::Init(LevelFileContentsStruct_ *c) {
    CParticleDef::Init(c);
    unknown_0 = 1;
    int size;
    bool inRepository;
    char *data = (char *)TLT_LoadFromRepository(contents->data[2]->text, &size, &inRepository);
    const SHAPE *shape = (const SHAPE *)(data + *(int *)(data + 20));
    EAGL::TAR *tar = new (EAGLInternal::EAGLMalloc(sizeof(EAGL::TAR), 0)) EAGL::TAR(shape);
    tar->SetClampMode(EAGL::CM_CLAMP);
    shapeFile = data;
    texture = tar;
    SetEmitDelay(contents->data[4]->value);
    SetEmitRate(contents->data[3]->value);
    SetLocMin(contents->data[7]->scalar, contents->data[8]->scalar, contents->data[9]->scalar);
    SetLocMax(contents->data[10]->scalar, contents->data[11]->scalar, contents->data[12]->scalar);
    SetVelMin(contents->data[13]->scalar, contents->data[14]->scalar, contents->data[15]->scalar);
    SetVelMax(contents->data[16]->scalar, contents->data[17]->scalar, contents->data[18]->scalar);
}
