// AI-assisted partial reconstruction from GR8E69. See docs/SceneObjects.md.
#if defined(DECOMP_COMPARE)
#include "profile.h"
#include "SerializeInput.h"
#include "AnimFactoryDefinition.h"
#include "GameSettings.h"

extern int g_bInMultiplayerMode;
void *TLT_LoadFromRepository(const char *, int *, bool *);

namespace EALA {
namespace Character {
class CollisionData {
  public:
    unsigned char unknown_00[2];
    unsigned char count;
    static unsigned int size_of(unsigned char);
    void DoSerialize(Serialize::Any &);
};
}
}

// The range map lives only for the in-place read. See StateLoad.cpp.
static inline CollisionData *ReadCollision(Serialize::In &stream) {
    CollisionData *data;
    {
        Serialize::In::Ranges ranges;
        stream.ranges = &ranges;
        data = (CollisionData *)stream.base;
        stream.start(data, CollisionData::size_of(data->count), 4);
        data->DoSerialize(stream);
        stream.finish(data);
        stream.ranges = 0;
    }
    return data;
}

void CAnimObjectFactory::LoadCollisionData(LevelFileContentsStruct_ *level, CAnimObjDef *def, bool light) {
    int slot[3];
    if (light) {
        slot[0] = 5;
        slot[1] = 6;
        slot[2] = 4;
    } else {
        slot[0] = 12;
        slot[1] = 13;
        slot[2] = 11;
    }
    if (level->data[slot[2]]->value) {
        const char *name;
        if (!g_bInMultiplayerMode) {
            int index;
            switch (g_GameSettings.Get_currentDifficulty()) {
            case 1:
                index = slot[0];
                break;
            case 2:
                index = slot[1];
                break;
            default:
                DebugMsg("Unknown difficulty level.  Assuming Level Hard\n");
            case 3:
                index = slot[2];
                break;
            }
            name = (const char *)level->data[index]->value;
            if (!name)
                name = (const char *)level->data[slot[2]]->value;
        } else {
            name = (const char *)level->data[slot[0]]->value;
        }
        int size;
        bool cached;
        char *bytes = (char *)TLT_LoadFromRepository(name, &size, &cached);
        if (!cached) {
            Serialize::In stream(bytes, size);
            bytes = (char *)ReadCollision(stream);
        }
        def->collision = (CollisionData *)bytes;
    } else {
        def->collision = 0;
    }
}
#endif
