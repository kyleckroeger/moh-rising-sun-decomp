// AI-assisted reconstruction of source/gfx/particledef.cpp, the particle definitions; see docs/ParticleRecipes.md.
#include "profile.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "TARExtension.h"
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
    EAGL::TAR *tar = new ("source/gfx/particledef.cpp:101") EAGL::TAR(shape);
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

bool CProcParticleDef::IsValid() { return contents != 0; }
void CProcParticleDef::SetEmitDelay(int x) {
    if (x <= 0)
        x = 1;
    contents->data[4]->value = x;
}
void CProcParticleDef::SetEmitRate(int x) {
    if (x <= 0)
        x = 1;
    contents->data[3]->value = x;
}

void CProcParticleDef::SetPartLifetime(float x) {
    if (!(x >= 0.0f))
        x = 0.0f;
    contents->data[36]->scalar = x;
}

void CProcParticleDef::SetLocMin(float x, float y, float z) {
    contents->data[7]->scalar = x;
    contents->data[8]->scalar = y;
    contents->data[9]->scalar = z;
    if (!(contents->data[10]->scalar >= x))
        contents->data[10]->scalar = x;
    if (!(contents->data[11]->scalar >= y))
        contents->data[11]->scalar = y;
    if (!(contents->data[12]->scalar >= z))
        contents->data[12]->scalar = z;
}

void CProcParticleDef::SetLocMax(float x, float y, float z) {
    contents->data[10]->scalar = x;
    contents->data[11]->scalar = y;
    contents->data[12]->scalar = z;
    if (!(contents->data[7]->scalar <= x))
        contents->data[7]->scalar = x;
    if (!(contents->data[8]->scalar <= y))
        contents->data[8]->scalar = y;
    if (!(contents->data[9]->scalar <= z))
        contents->data[9]->scalar = z;
}

void CProcParticleDef::SetVelMin(float x, float y, float z) {
    contents->data[13]->scalar = x;
    contents->data[14]->scalar = y;
    contents->data[15]->scalar = z;
    if (!(contents->data[16]->scalar >= x))
        contents->data[16]->scalar = x;
    if (!(contents->data[17]->scalar >= y))
        contents->data[17]->scalar = y;
    if (!(contents->data[18]->scalar >= z))
        contents->data[18]->scalar = z;
}

void CProcParticleDef::SetVelMax(float x, float y, float z) {
    contents->data[16]->scalar = x;
    contents->data[17]->scalar = y;
    contents->data[18]->scalar = z;
    if (!(contents->data[13]->scalar <= x))
        contents->data[13]->scalar = x;
    if (!(contents->data[14]->scalar <= y))
        contents->data[14]->scalar = y;
    if (!(contents->data[15]->scalar <= z))
        contents->data[15]->scalar = z;
}
