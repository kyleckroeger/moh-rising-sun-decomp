// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
#ifdef DECOMP_COMPARE
#include "profile.h"
#include <map>
#include <string.h>
#include "Weapon.h"
#include "Bullet.h"
#include "ParameterFile.h"

class CWeaponFactory {
  public:
    _STL::map<int, WeaponProperties_struct *> properties;
    unsigned char unknown_10[0x44 - 0x10];
    int count;
    void LoadWeaponParameters();
};

void CWeaponFactory::LoadWeaponParameters() {
    char *file = OpenParameterFile();
    memcpy(&count, file, 4);
    short offset = 12;
    for (int read = 0; read < count;) {
        short type;
        memcpy(&type, file + offset, 2);
        offset += 2;
        switch (type) {
        case 1: {
            short index;
            memcpy(&index, file + offset, 2);
            offset += 2;
            int crc;
            memcpy(&crc, file + offset, 4);
            if (properties.find(crc) == properties.end()) {
                WeaponProperties_struct *record = (WeaponProperties_struct *)DWI_alloc(
                    "source/weapons/weaponfactory.cpp:328", sizeof(*record), 1024);
                properties.insert(_STL::make_pair(crc, record));
                memcpy(record, file + offset, sizeof(*record));
            }
            offset += sizeof(WeaponProperties_struct);
            read++;
            break;
        }
        case 2:
            offset += sizeof(ProjectileBulletProperties_struct) + 2;
            break;
        case 3:
            offset += sizeof(ThrownBulletProperties_struct) + 2;
            break;
        }
    }
    TLT_CloseFile(file);
}
#endif
