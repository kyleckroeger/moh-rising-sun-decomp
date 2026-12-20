// AI-assisted GR8E69 level image and instance tables.
// See docs/research/compartment-instances.md and docs/research/level-setup.md.
#ifndef GAME_COMPARTMENT_INSTANCE_DATA_H
#define GAME_COMPARTMENT_INSTANCE_DATA_H

struct CompartmentModelData {
    struct Entry {
        void *data;
        int size;
    };
    int count;
    Entry entries[1]; // Counted array starting at +4.
};

struct InstanceDef {
    CompartmentModelData *models;
    int variationCount;
    int type;
    unsigned int unknown0c;
    struct Variation {
        unsigned int matrix[16], extra[4];
    } variations[1];
};

struct CompartmentInstanceTable {
    int count;
    InstanceDef *entries[1];
};

struct CompartmentMaterials;
struct PrimerTable;
class Serializable;

class CPTHeader {
  public:
    unsigned int unknown00, size;
    const char *textures;
    int textureSize;
    unsigned int unknown10;
    CompartmentModelData *animated;
    unsigned int unknown18;
    CompartmentModelData *registered;
    unsigned int unknown20;
    CompartmentModelData *swaps;
    unsigned int unknown28;
    CompartmentModelData *models;
    unsigned int unknown30;
    CompartmentInstanceTable *instances;
    unsigned int unknown38;
    CompartmentMaterials *materials;
    unsigned int unknown40;
    PrimerTable *primers[2];
    Serializable *root;
    unsigned int detailOffset;
};

#endif
