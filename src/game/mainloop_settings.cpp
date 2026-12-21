// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "Toilet.h"
#include "Objectives.h"
#include "Camera.h"
#include "Light.h"
#include "LoopScreen.h"
#include "Fog.h"
#include "LevelPlayer.h"
#include "EAGLMaterial.h"

extern "C" float sqrtf(float);
extern int g_NumPlayers;
void SetLandmarkStampString(const char *);
void SetTimeStampString(const char *);

static inline EAGL::RenderContextExtension &CurrentExtension() {
    return EAGL::Device::Get()->GetCurrentRenderContext()->extensionData;
}

static inline void FogColour(CFog &fog, CColor c) {
    fog.colour = *(const unsigned int *)&c;
    EAGL::Colour packed;
    unsigned int a = (c.a >> 1);
    unsigned int b = (c.b >> 1);
    unsigned int g = (c.g >> 1);
    unsigned int r = (c.r >> 1);
    packed.packed = (r << 24) | (g << 16) | (b << 8) | a;
    CurrentExtension().SetFogColour(packed);
}

static inline void ReadColour(LevelFileContentsStruct_ *level, int index, CColor &colour) {
    colour.r = level->data[index]->value;
    colour.g = level->data[index + 1]->value;
    colour.b = level->data[index + 2]->value;
}

static inline void ReadDirection(LevelFileContentsStruct_ *level, int index, CVector3 &direction) {
    direction.Set(level->data[index]->scalar, level->data[index + 1]->scalar, level->data[index + 2]->scalar);
    float length = sqrtf(direction.LengthSquared());
    if (length != 0.0f)
        direction *= 1.0f / length;
}

void LoadLevelSettings() {
    LevelFileContentsStruct_ *level = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    if (!g_GameSettings.GetCurrentSavePointID()) {
        if (level->data[101]->count > 1) {
            for (unsigned int i = 0; i < 4; ++i)
                g_GameSettings.SetCurrentCompartmentID(i, 0);
        }
        for (int i = 0; i < level->data[101]->count; ++i)
            g_GameSettings.SetCurrentCompartmentID(i, level->data[101]->values[i]);
    }
    float nearClip = level->data[5]->scalar;
    float farClip = level->data[6]->scalar;

    int mission = g_GameSettings.profile->saveData.mission - 1;
    int stage = g_GameSettings.profile->saveData.level - 1;
    int index = mission <= 1 ? mission * 10 + stage : 11;
    const char *location = g_pPopUpMessageHandler->tables[0].GetString(226 + index);
    const char *time = g_pPopUpMessageHandler->tables[0].GetString(238 + index);
    SetLandmarkStampString(location);
    SetTimeStampString(time);
    g_GameSettings.profile->saveData.unknownBits = level->data[70]->value;
    for (int i = 0; i < g_NumPlayers; ++i) {
        CCamera &camera = *(CCamera *)g_pPlayers[i]->camera;
        camera.nearClip = nearClip;
        camera.farClip = farClip;
        camera.cameraToClipValid = 0;
        camera.worldToClipValid = 0;
        camera.field_160 = 1;
    }

    CColor colour;
    colour.r = 0;
    colour.g = 0;
    colour.b = 0;
    colour.a = 255;
    CFog &fog = g_fog;
    ReadColour(level, 8, colour);
    CurrentExtension().SetFogEnable(false);
    FogColour(fog, colour);
    float start = level->data[11]->scalar;
    fog.start = start;
    fog.SetW();
    CurrentExtension().SetFogStart(start);
    float end = level->data[12]->scalar;
    fog.end = end;
    fog.SetW();
    CurrentExtension().SetFogEnd(end);
    ReadColour(level, 13, colour);
    g_screen.SetClearColor(colour);

    // Only slots 1 through 3 have explicit XYZ values in this routine.
    CVector3 direction;
    float intensity;
    ReadColour(level, 19, colour);
    intensity = level->data[22]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)0, direction, colour, intensity);
    ReadColour(level, 26, colour);
    ReadDirection(level, 23, direction);
    intensity = level->data[29]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)1, direction, colour, intensity);
    ReadColour(level, 33, colour);
    ReadDirection(level, 30, direction);
    intensity = level->data[36]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)2, direction, colour, intensity);
    ReadColour(level, 40, colour);
    ReadDirection(level, 37, direction);
    intensity = level->data[43]->scalar;
    CLight::SetDefaultLight((CLight::EDefaultLights)3, direction, colour, intensity);
}
