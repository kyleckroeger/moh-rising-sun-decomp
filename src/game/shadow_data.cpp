// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "CharacterShadow.h"
#include "ParticleDef.h"

static float g_FadeDistance = 30.0f;
static float g_ShadowAlpha = 0.5f;
static float g_ProjectionDistance = 3.0f;
static float g_ProjectionHeight = 1.5f;
static float g_ShadowScale = 0.5f;
static float g_zDeltaMin = 0.0f;
static float g_zDeltaMax = 1.0f;
static void *g_pImageData = 0;

void CCharacterShadow::InitData() {
    if (!g_pImageData) {
        LevelFileContentsStruct_ *settings = TLT_FindNextResourceByType((TLTResourceID)25, 0);
        g_pImageData = TLT_LoadFileFromLevelBigFile(settings->data[30]->text, 0);
        LevelFileContentsStruct_ *shadow = TLT_FindNextResourceByType((TLTResourceID)27, 0);
        if (shadow->data[60]->value) {
            g_pImageData = TLT_LoadFileFromLevelBigFile(shadow->data[61]->text, 0);
            g_FadeDistance = shadow->data[62]->scalar;
            g_ShadowAlpha = shadow->data[63]->scalar;
            g_ProjectionDistance = shadow->data[64]->scalar;
            g_ShadowScale = shadow->data[65]->scalar;
            g_ProjectionHeight = shadow->data[66]->scalar;
            g_zDeltaMin = shadow->data[67]->scalar;
            g_zDeltaMax = shadow->data[68]->scalar;
        }
    }
}
