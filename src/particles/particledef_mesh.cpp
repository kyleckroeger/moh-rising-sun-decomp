// AI-assisted reconstruction of the end of source/gfx/particledef.cpp: the mesh particle definition and the classes' tables; see
// docs/ParticleRecipes.md. The file's first part is particledef.cpp. Between them its .rodata has the label
// "source/gfx/particledef.cpp:400" and constants of functions that the original linker stripped.
#pragma implementation "ParticleDef.h"
#include "profile.h"
#include "TARExtension.h"
#include "StaticMesh.h"
#include "ParticleDef.h"
#include "DwiNew.h"
void *TLT_LoadFromRepository(const char *, int *, bool *);
// Parameter entries are in the recipe's list; see docs/ParticleRecipes.md for their indices.
CMeshParticleDef::CMeshParticleDef() {}
CMeshParticleDef::~CMeshParticleDef() {
    if (mesh) {
        delete mesh;
        mesh = 0;
    }
}
void CMeshParticleDef::Init(LevelFileContentsStruct_ *c) {
    CParticleDef::Init(c);
    unknown_0 = 2;
    int size;
    bool inRepository;
    StaticMesh *data = (StaticMesh *)TLT_LoadFromRepository(contents->data[2]->text, &size, &inRepository);
    mesh = new ("source/gfx/particledef.cpp:650") CStaticMesh(data, !inRepository);
    SetSystemLife(contents->data[4]->scalar, contents->data[5]->scalar);
    SetParticleLife(contents->data[6]->scalar, contents->data[7]->scalar);
    SetEmission(contents->data[8]->scalar, contents->data[9]->scalar);
    SetStartPos(contents->data[10]->scalar, contents->data[11]->scalar, contents->data[12]->scalar);
    SetStartBox(contents->data[13]->scalar, contents->data[15]->scalar, contents->data[14]->scalar);
    SetStartDir(contents->data[16]->scalar, contents->data[17]->scalar, contents->data[18]->scalar, contents->data[19]->scalar);
    SetStartSpeed(contents->data[20]->scalar, contents->data[21]->scalar);
    SetAccel(contents->data[22]->scalar, contents->data[23]->scalar, contents->data[24]->scalar, contents->data[25]->scalar);
    SetYaw(contents->data[26]->scalar, contents->data[27]->scalar, contents->data[32]->scalar, contents->data[33]->scalar);
    SetPitch(contents->data[28]->scalar, contents->data[29]->scalar, contents->data[34]->scalar, contents->data[35]->scalar);
    SetRoll(contents->data[30]->scalar, contents->data[31]->scalar, contents->data[36]->scalar, contents->data[37]->scalar);
    SetScale(contents->data[38]->scalar, contents->data[39]->scalar, contents->data[40]->scalar, contents->data[41]->scalar);
    SetStartColor(contents->data[42]->scalar, contents->data[43]->scalar, contents->data[44]->scalar, contents->data[45]->scalar);
    SetEndColor(contents->data[46]->scalar, contents->data[47]->scalar, contents->data[48]->scalar, contents->data[49]->scalar);
}
bool CMeshParticleDef::IsValid() { return contents != 0; }
void CMeshParticleDef::SetSystemLife(float life, float variance) {
    if (!(life >= 0.0f))
        life = 0.0f;
    if (!(variance >= 0.0f))
        variance = 0.0f;
    if (!(life - variance >= 0.0f))
        variance = life;
    contents->data[4]->scalar = life;
    contents->data[5]->scalar = variance;
}
void CMeshParticleDef::SetParticleLife(float life, float variance) {
    if (!(life > 0.0f))
        life = 0.001f;
    if (!(variance >= 0.0f))
        variance = 0.0f;
    if (!(life - variance >= 0.0f))
        variance = life;
    contents->data[6]->scalar = life;
    contents->data[7]->scalar = variance;
}
void CMeshParticleDef::SetEmission(float rate, float variance) {
    if (!(rate >= 0.001f))
        rate = 0.001f;
    if (!(variance >= 0.0f))
        variance = 0.0f;
    contents->data[8]->scalar = rate;
    contents->data[9]->scalar = variance;
}
void CMeshParticleDef::SetStartPos(float x, float y, float z) {
    contents->data[10]->scalar = x;
    contents->data[11]->scalar = y;
    contents->data[12]->scalar = z;
}
void CMeshParticleDef::SetStartBox(float x, float y, float z) {
    if (!(x >= 0.0f))
        x = 0.0f;
    if (!(y >= 0.0f))
        y = 0.0f;
    if (!(z >= 0.0f))
        z = 0.0f;
    contents->data[13]->scalar = x;
    contents->data[15]->scalar = y;
    contents->data[14]->scalar = z;
}
void CMeshParticleDef::SetStartDir(float x, float y, float z, float spread) {
    contents->data[16]->scalar = x;
    contents->data[17]->scalar = y;
    contents->data[18]->scalar = z;
    contents->data[19]->scalar = spread;
}
void CMeshParticleDef::SetStartSpeed(float speed, float variance) {
    contents->data[20]->scalar = speed;
    contents->data[21]->scalar = variance;
}
void CMeshParticleDef::SetAccel(float x, float y, float z, float scale) {
    if (!(scale >= 0.0f))
        scale = 0.0f;
    if (!(scale <= 1.0f))
        scale = 1.0f;
    contents->data[22]->scalar = x;
    contents->data[23]->scalar = y;
    contents->data[24]->scalar = z;
    contents->data[25]->scalar = scale;
}
void CMeshParticleDef::SetYaw(float a, float b, float c, float d) {
    contents->data[26]->scalar = a;
    contents->data[27]->scalar = b;
    contents->data[32]->scalar = c;
    contents->data[33]->scalar = d;
}
void CMeshParticleDef::SetPitch(float a, float b, float c, float d) {
    contents->data[28]->scalar = a;
    contents->data[29]->scalar = b;
    contents->data[34]->scalar = c;
    contents->data[35]->scalar = d;
}
void CMeshParticleDef::SetRoll(float a, float b, float c, float d) {
    contents->data[30]->scalar = a;
    contents->data[31]->scalar = b;
    contents->data[36]->scalar = c;
    contents->data[37]->scalar = d;
}
void CMeshParticleDef::SetScale(float start, float startVariance, float end, float endVariance) {
    if (!(start >= 0.0f))
        start = 0.0f;
    if (!(startVariance >= 0.0f))
        startVariance = 0.0f;
    if (!(start - startVariance >= 0.0f))
        startVariance = start;
    if (!(end >= 0.0f))
        end = 0.0f;
    if (!(endVariance >= 0.0f))
        endVariance = 0.0f;
    if (!(end - endVariance >= 0.0f))
        endVariance = end;
    contents->data[38]->scalar = start;
    contents->data[39]->scalar = startVariance;
    contents->data[40]->scalar = end;
    contents->data[41]->scalar = endVariance;
}
void CMeshParticleDef::SetStartColor(float r, float g, float b, float a) {
    if (!(r >= 0.0f))
        r = 0.0f;
    if (!(g >= 0.0f))
        g = 0.0f;
    if (!(b >= 0.0f))
        b = 0.0f;
    if (!(a >= 0.0f))
        a = 0.0f;
    if (!(r <= 255.0f))
        r = 255.0f;
    if (!(g <= 255.0f))
        g = 255.0f;
    if (!(b <= 255.0f))
        b = 255.0f;
    if (!(a <= 255.0f))
        a = 255.0f;
    contents->data[42]->scalar = r;
    contents->data[43]->scalar = g;
    contents->data[44]->scalar = b;
    contents->data[45]->scalar = a;
}
void CMeshParticleDef::SetEndColor(float r, float g, float b, float a) {
    if (!(r >= 0.0f))
        r = 0.0f;
    if (!(g >= 0.0f))
        g = 0.0f;
    if (!(b >= 0.0f))
        b = 0.0f;
    if (!(a >= 0.0f))
        a = 0.0f;
    if (!(r <= 255.0f))
        r = 255.0f;
    if (!(g <= 255.0f))
        g = 255.0f;
    if (!(b <= 255.0f))
        b = 255.0f;
    if (!(a <= 255.0f))
        a = 255.0f;
    contents->data[46]->scalar = r;
    contents->data[47]->scalar = g;
    contents->data[48]->scalar = b;
    contents->data[49]->scalar = a;
}
