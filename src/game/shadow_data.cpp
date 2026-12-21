// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "CharacterShadow.h"
#include "ParticleDef.h"
enum TLTResourceID { TLTResourceUnknown = 0 };
LevelFileContentsStruct_ *TLT_FindNextResourceByType(TLTResourceID, LevelFileContentsStruct_ *);
void *TLT_LoadFileFromLevelBigFile(const char *, int *);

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
        g_pImageData = TLT_LoadFileFromLevelBigFile(settings->entries[30]->value.text, 0);
        LevelFileContentsStruct_ *shadow = TLT_FindNextResourceByType((TLTResourceID)27, 0);
        if (shadow->entries[60]->value.integer) {
            g_pImageData = TLT_LoadFileFromLevelBigFile(shadow->entries[61]->value.text, 0);
            g_FadeDistance = shadow->entries[62]->value.scalar;
            g_ShadowAlpha = shadow->entries[63]->value.scalar;
            g_ProjectionDistance = shadow->entries[64]->value.scalar;
            g_ShadowScale = shadow->entries[65]->value.scalar;
            g_ProjectionHeight = shadow->entries[66]->value.scalar;
            g_zDeltaMin = shadow->entries[67]->value.scalar;
            g_zDeltaMax = shadow->entries[68]->value.scalar;
        }
    }
}
