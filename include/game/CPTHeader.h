// A compartment file (.cpt) as it lies in memory: Init reads it in place through a Serialize stream, which turns
// offsets into pointers. CPTHeader and InstanceDef are named in the symbols; the other names are inferred.
// See docs/research/compartment-instances.md and docs/research/level-setup.md.
#ifndef GAME_CPT_HEADER_H
#define GAME_CPT_HEADER_H

class PartitionNode;
struct MaterialAnimList;

struct CompartmentModelData {
    struct Entry {
        void *data;
        int size;
    };
    int count;
    Entry entries[1]; // Counted array starting at +4.
};

// A model placed several times.
struct InstanceDef {
    CompartmentModelData *models;
    int variationCount;
    int type; // 1: every variation has its own model.
    unsigned int unknown0c;
    struct Variation {
        unsigned int matrix[16];
        unsigned int scale, offset; // Colours of the instance, four bytes each.
        unsigned int unknown48[2];
    } variations[1];
};
typedef char CheckInstanceDefSize[sizeof(InstanceDef) == 96 ? 1 : -1];

struct CompartmentInstanceTable {
    int count;
    InstanceDef *entries[1];
};

// The groups of one model that belong together, by first group.
struct PrimerTable {
    int unknown00;
    int count;
    int end;
    struct Range {
        int unknown00;
        int start;
    } ranges[1];
};

// An entry of the swap table: a texture on one group of a model that the game switches by hand.
struct CompartmentSwap {
    unsigned int name; // The shape's four characters.
    char group[40];
    int model; // Little endian.
    int shapeIndex; // Set by Init: the index among the compartment's swap shapes.
};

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
    MaterialAnimList *materialAnims;
    unsigned int unknown40;
    PrimerTable *primers[2]; // One per model.
    PartitionNode *root;
    unsigned int detailOffset; // Of the detail collision database, which ends the file.
};
typedef char CheckCPTHeaderSize[sizeof(CPTHeader) == 84 ? 1 : -1];
#endif
