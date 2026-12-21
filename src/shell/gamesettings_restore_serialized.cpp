// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "GameSettingsViews.h"
#include "CameraShake.h"
#include "ScriptFog.h"
#include "Objectives.h"
#include "TriggerObject.h"

int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);

static inline void RestoreFogStart(float start) {
    g_fog.start = start;
    g_fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogStart(start);
}

static inline void RestoreFogEnd(float end) {
    g_fog.end = end;
    g_fog.SetW();
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogEnd(end);
}

static inline void RestoreFogColour(FogChannels c) {
    g_fog.colour = *(unsigned int *)&c;
    EAGL::Colour colour;
    unsigned int a = (c.a >> 1);
    unsigned int b = (c.b >> 1);
    unsigned int g = (c.g >> 1);
    unsigned int r = (c.r >> 1);
    colour.packed = (r << 24) | (g << 16) | (b << 8) | a;
    ContextExtension(EAGL::Device::Get()->GetCurrentRenderContext())->SetFogColour(colour);
}

void CGameSettings::RestoreSerializedData() {
    if (profile->saveData.savePointID) {
        serializeMode = 2;
        profile->saveData.buffer.LoadBegin();
        g_Objectives.Serialize();
        int players;
        SerializeValue(players, 4);
        for (int i = 0; i < g_NumPlayers; ++i) g_scene.GetPlayer(i)->RestoreSaveData();
        FogChannels colour;
        float start, end;
        SerializeValue(start);
        SerializeValue(end);
        SerializeValue(colour.r);
        SerializeValue(colour.g);
        SerializeValue(colour.b);
        SerializeValue(colour.a);
        RestoreFogStart(start);
        RestoreFogEnd(end);
        RestoreFogColour(colour);
        TriggerObject::Load();
        profile->saveData.buffer.LoadEnd();
        serializeMode = 0;
        BSSendMessage(393, 0, 0, 0, (void *)g_GameSettings.GetCurrentSavePointID());
    }
}
