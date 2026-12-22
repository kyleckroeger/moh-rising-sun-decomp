// AI-assisted partial reconstruction from GR8E69. See docs/Weapons.md.
#if defined(DECOMP_COMPARE)
#include "CameraShake.h"
#include "Toilet.h"
#include "StringCRC.h"
#include "Objectives.h"
#include "PlacementNew.h"
#include <stdio.h>

extern int g_bInMultiplayerMode;

static inline float ReadFloat(LevelFileContentsStruct_ *level, int i) {
    return *(float *)level->data[i]->values;
}

static inline const char *ReadString(LevelFileContentsStruct_ *level, int i) {
    return *(const char **)level->data[i]->values;
}

static inline CSprite *MakeSprite(void *storage, const char *name) {
    CSprite *sprite = 0;
    if (storage)
        sprite = ::new (storage) CSprite(name, CSprite::SpriteLoadUnknown1);
    return sprite;
}

void CPlayerWeaponObject::InitProperties(LevelFileContentsStruct_ *level) {
    CVector3 v;
    v.Set(ReadFloat(level, 11), ReadFloat(level, 12), ReadFloat(level, 13));
    field_340 = v;
    v.Set(ReadFloat(level, 14), ReadFloat(level, 15), ReadFloat(level, 16));
    field_350 = v;
    v.Set(ReadFloat(level, 17), ReadFloat(level, 18), ReadFloat(level, 19));
    if (v.x == 0.0f)
        v.x = 1.0f;
    if (v.y == 0.0f)
        v.y = 1.0f;
    CVector3 *scaleVector = &v;
    if (scaleVector->z == 0.0f)
        scaleVector->z = 1.0f;
    field_360 = v;
    float amount = ReadFloat(level, 21);
    if (!(amount > 0.0f))
        amount = 1.0f;
    field_380 = amount;
    field_3a4 = level->data[20]->value;
    field_3ac = level->data[22]->value;

    unsigned char *storage = (unsigned char *)this + 0x400;
    aimOverlay = 0;
    const char *overlay = ReadString(level, 3);
    if (overlay) {
        aimOverlay = MakeSprite(storage, overlay);
        storage = (unsigned char *)this + 0x400 + sizeof(CSprite);
    }
    crosshair = 0;
    const char *sight = ReadString(level, 4);
    if (sight)
        crosshair = MakeSprite(storage, sight);

    float pitch = ReadFloat(level, 24);
    float yaw = ReadFloat(level, 25);
    float scale = ReadFloat(level, 26);
    if (scale == 0.0f)
        scale = 1.0f;
    if (g_bInMultiplayerMode) {
        yaw *= 0.75f;
        pitch *= 0.75f;
        scale *= 0.75f;
    }
    recoilYaw = yaw;
    recoilPitch = pitch;
    field_394 = scale;
    field_398 = ReadFloat(level, 23);
    field_384 = ReadFloat(level, 27);
    field_388 = ReadFloat(level, 28);
    field_3a0 = level->data[10]->value;
    SetAnimFolder(ReadString(level, 7));
    unsigned int crc = GetStringCRC(ReadString(level, 6));
    const char *label = g_pPopUpMessageHandler->tables[0].GetStringFromCRC(crc);
    if (!label) {
        label = "ZZZ in .cpp! (dwc)";
        printf(" ############### Warning: Weapon >%s< not localized!\n", ReadString(level, 6));
    }
    SetWeaponName(label);
}
#endif
