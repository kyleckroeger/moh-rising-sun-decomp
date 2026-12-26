// AI-assisted reconstruction from GR8E69; see docs/Bullets.md. The 32-byte record that travels with a hit event: a bullet,
// blow or explosion fills it, and scripts read it. The type's name is original; the member names are descriptive.
#ifndef GAME_HIT_BY_BULLET_INFO_H
#define GAME_HIT_BY_BULLET_INFO_H
struct BSObject;
// Original enum tag; script bullet-type numbers are used directly.
enum EScriptBulletType { ScriptBulletTypeUnknown = 0 };
int GetClassFromBulletType(EScriptBulletType);

struct BS_STRUCT_HitByBulletInfo_struct {
    BSObject *source; // Who fired; null if unknown.
    float damage;
    int direction;    // +0x08; bullets give a quarter 0-3; blows and explosions give 1 if the object faces away from them.
    int bulletType;   // +0x0c
    int location;     // +0x10; the body part or shot location.
    int hitCount;     // +0x14; a soldier counts the hits of one burst here.
    float offsetX, offsetY; // +0x18; the hit position relative to the object.
};
typedef char HitByBulletInfoSizeCheck[sizeof(BS_STRUCT_HitByBulletInfo_struct) == 32 ? 1 : -1];
#endif
