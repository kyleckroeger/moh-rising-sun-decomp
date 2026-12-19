// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
#include "Bullet.h"
#include "Weapon.h"
#include "ParameterFile.h"
#include <string.h>

void _ConvertShapeNamePostfixForPlatform(char *);

class CBulletFactory {
  public:
    ProjectileBulletProperties_struct *projectileProperties;
    ThrownBulletProperties_struct *thrownProperties;
    void LoadBulletParameters();
};

void CBulletFactory::LoadBulletParameters() {
    char *file = OpenParameterFile();
    int projectiles, thrown;
    memcpy(&projectiles, file + 4, 4);
    memcpy(&thrown, file + 8, 4);
    projectileProperties = (ProjectileBulletProperties_struct *)DWI_alloc(
        "source/weapons/bulletfactory.cpp:465", projectiles * sizeof(*projectileProperties), 1024);
    thrownProperties = (ThrownBulletProperties_struct *)DWI_alloc(
        "source/weapons/bulletfactory.cpp:466", thrown * sizeof(*thrownProperties), 1024);

    short offset = 12;
    for (int read = 0; read < thrown + projectiles;) {
        short type;
        memcpy(&type, file + offset, 2);
        offset += 2;
        switch (type) {
        case 1:
            offset += 2;
            _ConvertShapeNamePostfixForPlatform(((WeaponProperties_struct *)(file + offset))->iconName);
            offset += sizeof(WeaponProperties_struct);
            break;
        case 2: {
            short index;
            memcpy(&index, file + offset, 2);
            offset += 2;
            ProjectileBulletProperties_struct *record = (ProjectileBulletProperties_struct *)(file + offset);
            _ConvertShapeNamePostfixForPlatform(record->name);
            memcpy(&projectileProperties[index], record, sizeof(*record));
            offset += sizeof(*record);
            read++;
            break;
        }
        case 3: {
            short index;
            memcpy(&index, file + offset, 2);
            offset += 2;
            ThrownBulletProperties_struct *record = (ThrownBulletProperties_struct *)(file + offset);
            _ConvertShapeNamePostfixForPlatform(record->name);
            memcpy(&thrownProperties[index], record, sizeof(*record));
            offset += sizeof(*record);
            read++;
            break;
        }
        }
    }
    TLT_CloseFile(file);
}
