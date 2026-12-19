// Codex-assisted adaptation from Frontline src/game/bulletfactory.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "Bullet.h"
#include "CameraShake.h"
extern "C" int strcmp(const char *, const char *);
class CBulletFactory {
  public:
    ProjectileBulletProperties_struct *projectileProperties;
    ThrownBulletProperties_struct *thrownProperties;
    void LoadBulletGUISprites();
    void DeleteBulletGUISprites();
};

void CBulletFactory::DeleteBulletGUISprites() {
    int i;
    int j;
    for (i = 0; i < 36; i++) {
        const char *name = projectileProperties[i].name;
        if (name[0]) {
            for (j = 0; j < i; j++) {
                if (strcmp(name, projectileProperties[j].name) == 0) {
                    projectileProperties[i].sprite = 0;
                    break;
                }
            }
            if (projectileProperties[i].sprite) {
                delete (CSprite *)projectileProperties[i].sprite;
                projectileProperties[i].sprite = 0;
            }
        }
    }
    for (i = 0; i < 12; i++) {
        const char *name = thrownProperties[i].name;
        if (name[0]) {
            for (j = 0; j < i; j++) {
                if (strcmp(name, thrownProperties[j].name) == 0) {
                    thrownProperties[i].sprite = 0;
                    break;
                }
            }
            if (thrownProperties[i].sprite) {
                delete (CSprite *)thrownProperties[i].sprite;
                thrownProperties[i].sprite = 0;
            }
        }
    }
}
