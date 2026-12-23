// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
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

// Descriptive stand-in for the labelled allocation operator.
static inline void *Allocate(unsigned int size, const char *label) {
    return DWI_alloc(label, size, 1024);
}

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
            const WeaponProperties_struct *source = (const WeaponProperties_struct *)(file + offset);
            int crc = source->crc;
            if (properties.find(crc) == properties.end()) {
                WeaponProperties_struct *record = (WeaponProperties_struct *)Allocate(sizeof(*record), "source/weapons/weaponfactory.cpp:328");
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
